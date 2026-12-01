# 🎓 Sistema CRUD de Alumnos - C++ & Web

¡Bienvenido al sistema de administración de alumnos! Este proyecto implementa un **CRUD completo** (Create, Read, Update, Delete) utilizando un servidor backend en **C++** (sin frameworks externos, con sockets puros) y un frontend en **HTML, CSS y JavaScript** (Vanilla).

La información se persiste de forma segura en un archivo de texto local.

---

## 🚀 Características

* **Backend en C++:** Servidor HTTP ligero construido desde cero usando sockets.
* **API RESTful:** Rutas limpias para manejar los recursos (`/api/alumnos`).
* **Persistencia:** Todos los cambios se guardan automáticamente en `usuarios.txt`.
* **Frontend Dinámico:** Interfaz interactiva que se comunica con el servidor mediante `fetch()`.
* **Diseño Personalizado:** Interfaz con fondo animado, paneles translúcidos y botones interactivos.

---

## 🛠️ Tecnologías Utilizadas

| Entorno | Tecnologías |
| :--- | :--- |
| **Backend** | C++ (Sockets, `<fstream>`, `<string>`, `<vector>`) |
| **Frontend** | HTML5, CSS3, JavaScript (ES6+) |
| **Persistencia** | Archivo de texto plano (`.txt`) |

---

## 📂 Estructura del Proyecto

```text
Mi-Proyecto/
│
├── servidor.cpp       # Código fuente del servidor en C++
├── servidor           # Ejecutable compilado
├── usuarios.txt       # Base de datos (se crea automáticamente)
│
├── index.html         # Interfaz gráfica del usuario
├── styless.css        # Estilos, diseño y fondo animado
├── app.js             # Lógica del cliente (Fetch API)
│
├── mi.png             # Logo del sistema
└── fondo.gif          # Imagen de fondo
