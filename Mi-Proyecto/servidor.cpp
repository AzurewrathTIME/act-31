#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>

using namespace std;

struct Alumno {
    string nombre;
    int edad;
    string matricula;
};

struct DatosAlumno {
    string nombre;
    int edad;
    string matricula;
    bool valido;
};

vector<Alumno> alumnos;

const string ARCHIVO = "usuarios.txt";
const int PUERTO = 8080;

string escaparJSON(const string& s) {
    string r;
    for (char c : s) {
        switch (c) {
            case '"':  r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n";  break;
            case '\r': r += "\\r";  break;
            case '\t': r += "\\t";  break;
            default:   r += c;
        }
    }
    return r;
}

bool cargarAlumnos() {
    alumnos.clear();
    ifstream archivo(ARCHIVO);
    if (!archivo.is_open()) return true;

    string linea;
    while (getline(archivo, linea)) {
        if (linea.empty()) continue;
        stringstream ss(linea);
        string nombre, edadStr, matricula;
        if (!getline(ss, nombre, '|')) continue;
        if (!getline(ss, edadStr, '|')) continue;
        if (!getline(ss, matricula)) continue;

        Alumno a;
        a.nombre = nombre;
        a.edad = atoi(edadStr.c_str());
        a.matricula = matricula;
        alumnos.push_back(a);
    }
    archivo.close();
    return true;
}

bool guardarAlumnos() {
    ofstream archivo(ARCHIVO);
    if (!archivo.is_open()) return false;

    for (const auto& a : alumnos) {
        archivo << a.nombre << "|" << a.edad << "|" << a.matricula << "\n";
    }
    archivo.close();
    return !archivo.fail();
}

int buscarPorMatricula(const string& matricula) {
    for (size_t i = 0; i < alumnos.size(); i++) {
        if (alumnos[i].matricula == matricula) return (int)i;
    }
    return -1;
}

string extraerCuerpo(const string& peticion) {
    size_t pos = peticion.find("\r\n\r\n");
    if (pos == string::npos) return "";
    return peticion.substr(pos + 4);
}

string extraerValorJSON(const string& json, const string& clave) {
    string patron = "\"" + clave + "\"";
    size_t pos = json.find(patron);
    if (pos == string::npos) return "";

    size_t dosPuntos = json.find(':', pos + patron.length());
    if (dosPuntos == string::npos) return "";

    size_t i = dosPuntos + 1;
    while (i < json.length() && (json[i] == ' ' || json[i] == '\t')) i++;

    if (i >= json.length()) return "";

    if (json[i] == '"') {
        i++;
        string valor;
        while (i < json.length() && json[i] != '"') {
            if (json[i] == '\\' && i + 1 < json.length()) {
                i++;
                switch (json[i]) {
                    case 'n': valor += '\n'; break;
                    case 't': valor += '\t'; break;
                    case 'r': valor += '\r'; break;
                    case '"': valor += '"';  break;
                    case '\\': valor += '\\'; break;
                    default: valor += json[i];
                }
            } else {
                valor += json[i];
            }
            i++;
        }
        return valor;
    } else {
        string valor;
        while (i < json.length() && json[i] != ',' && json[i] != '}' && json[i] != ' ') {
            valor += json[i];
            i++;
        }
        return valor;
    }
}

DatosAlumno parsearAlumno(const string& cuerpo) {
    DatosAlumno d;
    d.valido = false;
    d.edad = 0;

    d.nombre = extraerValorJSON(cuerpo, "nombre");
    d.matricula = extraerValorJSON(cuerpo, "matricula");
    string edadStr = extraerValorJSON(cuerpo, "edad");

    if (d.nombre.empty() || d.matricula.empty() || edadStr.empty()) return d;

    for (char c : edadStr) {
        if (!isdigit(c)) return d;
    }

    d.edad = atoi(edadStr.c_str());
    if (d.edad <= 0) return d;

    d.valido = true;
    return d;
}

string construirRespuesta(int codigo, const string& mime, const string& cuerpo) {
    string estado;
    switch (codigo) {
        case 200: estado = "OK"; break;
        case 201: estado = "Created"; break;
        case 204: estado = "No Content"; break;
        case 400: estado = "Bad Request"; break;
        case 404: estado = "Not Found"; break;
        case 405: estado = "Method Not Allowed"; break;
        case 409: estado = "Conflict"; break;
        case 415: estado = "Unsupported Media Type"; break;
        case 500: estado = "Internal Server Error"; break;
        default:  estado = "OK"; break;
    }

    ostringstream respuesta;
    respuesta << "HTTP/1.1 " << codigo << " " << estado << "\r\n";
    respuesta << "Content-Type: " << mime << "\r\n";
    respuesta << "Content-Length: " << cuerpo.length() << "\r\n";
    respuesta << "Access-Control-Allow-Origin: *\r\n";
    respuesta << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    respuesta << "Access-Control-Allow-Headers: Content-Type\r\n";
    respuesta << "Connection: close\r\n";
    respuesta << "\r\n";
    respuesta << cuerpo;
    return respuesta.str();
}

string leerArchivo(const string& ruta) {
    ifstream archivo(ruta, ios::binary);
    if (!archivo.is_open()) return "";
    ostringstream ss;
    ss << archivo.rdbuf();
    return ss.str();
}

string obtenerMime(const string& ruta) {
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".html") return "text/html; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".css")  return "text/css; charset=utf-8";
    if (ruta.size() >= 3 && ruta.substr(ruta.size() - 3) == ".js")   return "application/javascript; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".png")  return "image/png";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".jpg")  return "image/jpeg";
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".jpeg") return "image/jpeg";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".gif")  return "image/gif";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".svg")  return "image/svg+xml";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".ico")  return "image/x-icon";
    return "text/plain; charset=utf-8";
}

string manejarPeticion(const string& peticion) {
    size_t finLinea = peticion.find("\r\n");
    if (finLinea == string::npos) {
        return construirRespuesta(400, "application/json; charset=utf-8",
                                  "{\"error\":\"Petición inválida\"}");
    }

    string primeraLinea = peticion.substr(0, finLinea);
    stringstream ss(primeraLinea);
    string metodo, ruta, version;
    ss >> metodo >> ruta >> version;

    if (metodo == "OPTIONS") {
        return construirRespuesta(204, "text/plain", "");
    }

    size_t posQuery = ruta.find('?');
    if (posQuery != string::npos) ruta = ruta.substr(0, posQuery);

    size_t posHash = ruta.find('#');
    if (posHash != string::npos) ruta = ruta.substr(0, posHash);

    if (ruta == "/api/alumnos" && metodo == "GET") {
        string json = "[";
        for (size_t i = 0; i < alumnos.size(); i++) {
            const auto& a = alumnos[i];
            if (i > 0) json += ",";
            json += "{\"nombre\":\""    + escaparJSON(a.nombre)    + "\","
                  + "\"edad\":"         + to_string(a.edad)        + ","
                  + "\"matricula\":\""  + escaparJSON(a.matricula) + "\"}";
        }
        json += "]";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta == "/api/alumnos" && metodo == "POST") {
        string cuerpo = extraerCuerpo(peticion);
        DatosAlumno d = parsearAlumno(cuerpo);

        if (!d.valido) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"error\":\"Datos inválidos\"}");
        }

        if (buscarPorMatricula(d.matricula) != -1) {
            return construirRespuesta(409, "application/json; charset=utf-8",
                                      "{\"error\":\"Matrícula duplicada\"}");
        }

        Alumno nuevo;
        nuevo.nombre = d.nombre;
        nuevo.edad = d.edad;
        nuevo.matricula = d.matricula;
        alumnos.push_back(nuevo);

        if (!guardarAlumnos()) {
            alumnos.pop_back();
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"error\":\"Error al guardar\"}");
        }

        string json = "{\"nombre\":\""    + escaparJSON(nuevo.nombre)    + "\","
                    + "\"edad\":"         + to_string(nuevo.edad)        + ","
                    + "\"matricula\":\""  + escaparJSON(nuevo.matricula) + "\"}";
        return construirRespuesta(201, "application/json; charset=utf-8", json);
    }
    else if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "GET") {
        string matricula = ruta.substr(13);
        int idx = buscarPorMatricula(matricula);
        if (idx == -1) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"error\":\"No encontrado\"}");
        }
        const auto& a = alumnos[idx];
        string json = "{\"nombre\":\""    + escaparJSON(a.nombre)    + "\","
                    + "\"edad\":"         + to_string(a.edad)        + ","
                    + "\"matricula\":\""  + escaparJSON(a.matricula) + "\"}";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "PUT") {
        string matricula = ruta.substr(13);
        int idx = buscarPorMatricula(matricula);

        if (idx == -1) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"error\":\"Alumno no encontrado\"}");
        }

        string cuerpo = extraerCuerpo(peticion);
        DatosAlumno d = parsearAlumno(cuerpo);

        if (!d.valido) {
            return construirRespuesta(400, "application/json; charset=utf-8",
                                      "{\"error\":\"Datos inválidos\"}");
        }

        Alumno respaldo = alumnos[idx];
        alumnos[idx].nombre = d.nombre;
        alumnos[idx].edad   = d.edad;

        if (!guardarAlumnos()) {
            alumnos[idx] = respaldo;
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"error\":\"Error al guardar\"}");
        }

        string json = "{\"nombre\":\""    + escaparJSON(alumnos[idx].nombre)    + "\","
                    + "\"edad\":"         + to_string(alumnos[idx].edad)         + ","
                    + "\"matricula\":\""  + escaparJSON(alumnos[idx].matricula) + "\"}";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta.rfind("/api/alumnos/", 0) == 0 && metodo == "DELETE") {
        string matricula = ruta.substr(13);
        int idx = buscarPorMatricula(matricula);

        if (idx == -1) {
            return construirRespuesta(404, "application/json; charset=utf-8",
                                      "{\"error\":\"Alumno no encontrado\"}");
        }

        Alumno respaldo = alumnos[idx];
        alumnos.erase(alumnos.begin() + idx);

        if (!guardarAlumnos()) {
            alumnos.insert(alumnos.begin() + idx, respaldo);
            return construirRespuesta(500, "application/json; charset=utf-8",
                                      "{\"error\":\"Error al guardar\"}");
        }

        return construirRespuesta(200, "application/json; charset=utf-8",
                                  "{\"ok\":true}");
    }
    else if (ruta.rfind("/api/", 0) == 0) {
        return construirRespuesta(405, "application/json; charset=utf-8",
                                  "{\"error\":\"Método no permitido\"}");
    }

    if (metodo == "GET") {
        string archivo = (ruta == "/" || ruta.empty()) ? "index.html" : ruta.substr(1);
        
        string contenido = leerArchivo(archivo);
        
        if (contenido.empty()) {
            contenido = leerArchivo("Public/" + archivo);
        }
        
        if (contenido.empty()) {
            contenido = leerArchivo("public/" + archivo);
        }

        if (contenido.empty()) {
            return construirRespuesta(404, "text/html; charset=utf-8",
                                      "<h1>404 - No encontrado</h1>");
        }
        return construirRespuesta(200, obtenerMime(archivo), contenido);
    }

    return construirRespuesta(404, "application/json; charset=utf-8",
                              "{\"error\":\"Ruta no encontrada\"}");
}

int main() {
    signal(SIGPIPE, SIG_IGN);

    cargarAlumnos();
    cout << "Alumnos cargados: " << alumnos.size() << endl;

    int servidor = socket(AF_INET, SOCK_STREAM, 0);
    if (servidor == -1) {
        cerr << "Error al crear el socket" << endl;
        return 1;
    }

    int opcion = 1;
    setsockopt(servidor, SOL_SOCKET, SO_REUSEADDR, &opcion, sizeof(opcion));

    sockaddr_in direccion;
    memset(&direccion, 0, sizeof(direccion));
    direccion.sin_family = AF_INET;
    direccion.sin_addr.s_addr = INADDR_ANY;
    direccion.sin_port = htons(PUERTO);

    if (bind(servidor, (sockaddr*)&direccion, sizeof(direccion)) == -1) {
        cerr << "Error en bind" << endl;
        close(servidor);
        return 1;
    }

    if (listen(servidor, 10) == -1) {
        cerr << "Error en listen" << endl;
        close(servidor);
        return 1;
    }

    cout << "Servidor escuchando en http://localhost:" << PUERTO << endl;

    while (true) {
        sockaddr_in cliente;
        socklen_t tamCliente = sizeof(cliente);
        int socketCliente = accept(servidor, (sockaddr*)&cliente, &tamCliente);
        if (socketCliente == -1) continue;

        char buffer[65536];
        memset(buffer, 0, sizeof(buffer));
        int bytesLeidos = recv(socketCliente, buffer, sizeof(buffer) - 1, 0);

        if (bytesLeidos > 0) {
            string peticion(buffer, bytesLeidos);
            string respuesta = manejarPeticion(peticion);
            send(socketCliente, respuesta.c_str(), respuesta.length(), 0);
        }

        close(socketCliente);
    }

    close(servidor);
    return 0;
}