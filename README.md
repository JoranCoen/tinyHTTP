# TinyHTTP

A minimal HTTP server written in C for serving HTML, CSS, JS, and image files. Lightweight and educational, perfect for learning how HTTP servers work.

## Features

- Serves static files from a configurable root directory (`./www` by default)
- Supports HTML, CSS, JS, PNG, JPG, and GIF with correct MIME types
- Logs incoming HTTP requests to the terminal
- Graceful shutdown with `Ctrl+C`
- Sequential request handling

## Project Structure

www/
├── index.html
├── css/
│ └── style.css
└── js/
└── script.js

- Place your HTML, CSS, and JS files in these folders  
- CSS files go in `css/`  
- JS files go in `js/`  

## Usage

1. Compile the server:
```bash
gcc -Wall -Wextra -o tinyhttp server.c
```

2. Run the server:
```bash
./tinyhttp http.conf
```

3. Open your browser:
http://localhost:8080/

