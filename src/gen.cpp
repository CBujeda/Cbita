#include <iostream>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <functional>
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem; // Alias

// Definimos la firma (plantilla) que tendrán todas nuestras funciones de comandos.
// Todas recibirán una lista de argumentos (excluyendo el nombre del propio programa y comando).
using CommandFunc = std::function<void(const std::vector<std::string_view>&)>;

// --- Utils ---

bool guardarArchivo(const fs::path& rutaDirectorio, std::string_view nombreArchivo, std::string_view contenido) {
    fs::path rutaCompleta = rutaDirectorio / nombreArchivo;
    std::ofstream archivo(rutaCompleta);
    if (archivo.is_open()) {
        archivo << contenido;
        return true; 
    } 
    
    std::cerr << "Error: No se pudo crear o abrir el archivo en la ruta: " << rutaCompleta << '\n';
    return false;
}


// --- MÓDULOS DE COMANDOS ---

void cmd_genhtml(const std::vector<std::string_view>& args) {
    if (args.empty()) {
        std::cerr << "Error: 'html' necesita un nombre de archivo.\n";
        return;
    }
    std::string_view text = R"(<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Mi Página Web </title>
</head>
<body>

    <header>
        <h1>Bienvenid@s a mi sitio</h1>
    </header>

    <main>
        <p>Hello World</p>
    </main>

    <footer>
        <p>&copy; 2026 Mi Sitio Web</p>
    </footer>

</body>)";
    std::string_view name = args[0];
    if (guardarArchivo(".", name, text)) {
        std::cout << "Generando plantilla HTML en: " << name << std::endl;
    }else {
        std::cerr << "" << std::endl;
    }
}

void cmd_genpass(const std::vector<std::string_view>& args) {
    // genpass no necesita argumentos, así que los ignoramos
    std::cout << "Tu nueva contraseña es: xYz789#PqW\n"; 
}

void cmd_help(const std::vector<std::string_view>& args) {
    std::cout << "Comandos disponibles:\n"
              << "  html <archivo>  - Genera una plantilla HTML\n"
              << "  pass            - Genera una contraseña segura\n"
              << "  help            - Muestra esta ayuda\n";
}

/**
    Registro de comandos y opciones existentes
*/
const std::unordered_map<std::string_view, CommandFunc> comandos = {
    {"html", cmd_genhtml},
    {"pass", cmd_genpass},
    {"help", cmd_help}
};


int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Falta el comando. Usa '" << argv[0] << " help' para ver las opciones.\n";
        return 1;
    }

    std::string_view comandoSolicitado = argv[1];

    auto it = comandos.find(comandoSolicitado);                    // Buscamos el comando en nuestro mapa
    
    if (it != comandos.end()) {
        std::vector<std::string_view> argumentosComando;           // Empaquetamos el resto de argumentos (si los hay) en un vector limpio
        for (int i = 2; i < argc; ++i) {
            argumentosComando.push_back(argv[i]);
        }
        it->second(argumentosComando);                             // Ejecutamos la función asociada a ese comando
    } else {
        std::cerr << "Comando desconocido: '" << comandoSolicitado << "'.\n";
        return 1;
    }

    return 0;
}