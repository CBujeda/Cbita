#include <iostream>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <functional>
#include <ctime>
#include <cstdlib>
#include "utils/fileUtils.hpp"

// Definimos la firma (plantilla) que tendrán todas nuestras funciones de comandos.
// Todas recibirán una lista de argumentos (excluyendo el nombre del propio programa y comando).
using CommandFunc = std::function<void(const std::vector<std::string_view>&)>;

// --- Utils ---

/**
    Metodo el cual devuelve un número aleatorio en el rango
    inclusivo [min, max]
*/
int aleatoyRange(int min, int max){
    return std::rand() % (max - min + 1) + min;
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
    if (Utils::savefile(".", name, text)) {
        std::cout << "Generando plantilla HTML en: " << name << std::endl;
    }else {
        std::cerr << "" << std::endl;
    }
}

void cmd_genpass(const std::vector<std::string_view>& args) {

    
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
    std::srand(std::time(nullptr));    // Inicializamos la semilla de tiempo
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