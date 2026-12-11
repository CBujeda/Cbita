// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Clara Bujeda Muñoz (https://github.com/CBujeda/Cbita)

#include "games/wordle/wordle_storage.hpp"

#include "games/wordle/wordle_text.hpp"
#include "utils/exeInfo.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace cbita::games {

namespace fs = std::filesystem;

WordleStorage::WordleStorage(fs::path baseDir)
    : baseDir_(baseDir.empty() ? defaultBaseDir() : std::move(baseDir)) {}

fs::path WordleStorage::defaultBaseDir() {
    return Utils::obtenerCarpetaMadre() / "assets" / "wordle";
}

fs::path WordleStorage::usedWordsPath(const std::string& lang) const {
    return baseDir_ / ("used_words_" + lang + ".txt");
}

fs::path WordleStorage::historyPath(const std::string& lang) const {
    return baseDir_ / ("history_" + lang + ".tsv");
}

fs::path WordleStorage::statsPath(const std::string& lang) const {
    return baseDir_ / ("stats_" + lang + ".cfg");
}

fs::path WordleStorage::dailyStatePath(const std::string& lang) const {
    return baseDir_ / ("daily_state_" + lang + ".cfg");
}

bool WordleStorage::writeFileAtomic(const fs::path& path, const std::string& content) {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) {
        return false;
    }

    const fs::path tmpPath = path.string() + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            return false;
        }
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.flush();
        if (!out.good()) {
            return false;
        }
    }

    fs::rename(tmpPath, path, ec);
    if (ec) {
        fs::remove(tmpPath, ec);
        return false;
    }
    return true;
}

bool WordleStorage::ensureInitialized() {
    std::error_code ec;
    fs::create_directories(langDir(), ec);
    if (ec) {
        return false;
    }

    syncBundledLanguages();

    const fs::path esPath = langDir() / "es.txt";
    if (!fs::exists(esPath, ec)) {
        writeFallbackSpanishDictionary(esPath);
    }

    if (!fs::exists(configPath(), ec)) {
        saveConfig(WordleConfig{});
    }

    migrateLegacyDailyState();
    return true;
}

void WordleStorage::syncBundledLanguages() const {
    const fs::path exeDir = Utils::obtenerCarpetaMadre();
    const std::vector<fs::path> candidates = {
        exeDir / ".." / "src" / "apps" / "game" / "games" / "wordle" / "lang",
        fs::current_path() / "src" / "apps" / "game" / "games" / "wordle" / "lang"
    };

    for (const auto& srcLangDir : candidates) {
        std::error_code ec;
        if (!fs::exists(srcLangDir, ec) || !fs::is_directory(srcLangDir, ec)) {
            continue;
        }
        for (const auto& entry : fs::directory_iterator(srcLangDir, ec)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".txt") {
                continue;
            }
            const fs::path dst = langDir() / entry.path().filename();
            if (!fs::exists(dst, ec)) {
                fs::copy_file(entry.path(), dst, fs::copy_options::overwrite_existing, ec);
            }
        }
        break;
    }
}

void WordleStorage::writeFallbackSpanishDictionary(const fs::path& targetFile) const {
    static const char* kFallbackWords[] = {
        "abeja", "abril", "abrir", "acero", "actor", "aguja", "ahora", "amigo", "ancho", "andar",
        "angel", "antes", "apoyo", "arbol", "arena", "aroma", "arroz", "astro", "autor", "avion",
        "ayuda", "baile", "bajar", "balon", "banco", "barco", "basta", "beber", "bello", "bolsa",
        "borde", "boton", "bravo", "brazo", "breve", "brisa", "broma", "bruja", "bueno", "cable",
        "cabra", "caldo", "calle", "calma", "calor", "campo", "canal", "canto", "capaz", "carga",
        "carne", "carro", "carta", "casas", "casco", "causa", "cazar", "cebra", "ceder", "celda",
        "cenar", "cerca", "cerdo", "cerro", "cesta", "chica", "chico", "ciclo", "cielo", "cinco",
        "cinta", "circo", "cisne", "clara", "claro", "clase", "clave", "clavo", "clima", "cobre",
        "coche", "color", "comer", "comun", "coral", "corte", "corto", "cosas", "costa", "crear",
        "creer", "crema", "cruce", "crudo", "cuero", "cueva", "culpa", "curso", "curva", "danza",
        "datos", "deber", "debil", "decir", "dedos", "dejar", "denso", "desde", "deseo", "dicha",
        "dieta", "digno", "disco", "doble", "dolor", "donde", "drama", "ducha", "dudar", "duelo",
        "dulce", "durar", "enero", "enojo", "entre", "envio", "epoca", "error", "estar", "etapa",
        "etica", "exito", "extra", "facil", "falda", "falla", "falso", "falta", "fango", "farol",
        "fauna", "favor", "fecha", "feliz", "feria", "fibra", "ficha", "fiera", "final", "finca",
        "firma", "firme", "flaco", "flora", "flota", "fluir", "flujo", "fondo", "forma", "frase",
        "freno", "fresa", "frito", "fruta", "fruto", "fuego", "fuera", "fumar", "furia", "gafas",
        "gallo", "ganar", "ganso", "garra", "gasto", "gatos", "genio", "gente", "gesto", "girar",
        "globo", "golpe", "gordo", "gorra", "grada", "grado", "gramo", "grano", "grasa", "grave",
        "grifo", "grito", "grupo", "gruta", "guapa", "guapo", "guiar", "guion", "gusto", "haber",
        "habil", "habla", "hacer", "hacha", "hacia", "hadas", "hasta", "hebra", "hecho", "herir",
        "heroe", "hielo", "hiena", "hijos", "hilos", "himno", "hogar", "hojas", "hongo", "honor",
        "horas", "horno", "hotel", "hueco", "hueso", "huevo", "huida", "humor", "icono", "ideal",
        "ideas", "idolo", "igual", "impar", "islas", "jabon", "jamon", "jaque", "jarra", "jaula",
        "joven", "joyas", "juego", "jugar", "julio", "junio", "junta", "junto", "jurar", "justo",
        "karma", "kilos", "koala", "labio", "labor", "lados", "lagos", "lanza", "lapiz", "largo",
        "laser", "lavar", "lazos", "leche", "legal", "lejos", "lente", "lento", "leona", "letra",
        "leyes", "libra", "libre", "libro", "licor", "lider", "ligar", "limon", "lindo", "linea",
        "lista", "listo", "litro", "llama", "llano", "llave", "lleno", "lloro", "lobos", "local",
        "logro", "loros", "luces", "lucha", "lucir", "luego", "lugar", "lunar", "lunes", "madre",
        "magia", "magma", "magos", "malla", "malta", "mambo", "mando", "manga", "mango", "manos",
        "manta", "manto", "mapas", "marca", "marco", "marea", "mares", "marte", "marzo", "matar",
        "matiz", "mayor", "media", "medio", "medir", "mejor", "melon", "menor", "menos", "menta",
        "mente", "mesas", "meses", "metal", "meter", "metro", "micro", "miedo", "milla", "mirar",
        "misil", "mismo", "mitad", "mixto", "mojar", "molde", "moler", "momia", "monja", "monos",
        "monte", "moral", "morir", "morro", "morsa", "mosca", "motel", "motor", "mover", "movil",
        "mucho", "mudar", "muela", "mujer", "multa", "mundo", "mural", "musgo", "muslo", "mutuo",
        "nacer", "nadar", "nadie", "naipe", "nariz", "naval", "naves", "negar", "negro", "nicho",
        "nieto", "nieve", "ninfa", "ninja", "niñez", "niños", "nivel", "noble", "noche", "nogal",
        "norma", "norte", "notar", "notas", "novel", "novia", "novio", "nubes", "nudos", "nuera",
        "nueva", "nueve", "nuevo", "nunca", "oasis", "obeso", "oblea", "obrar", "obras", "obvio",
        "ocaso", "odiar", "oeste", "ogros", "oidor", "ojala", "ojera", "oliva", "olivo", "omega",
        "ondas", "opaco", "opalo", "opera", "optar", "orden", "oreja", "orina", "oruga", "ostra",
        "otros", "oveja", "ovnis", "ozono", "pacto", "padre", "pagar", "palco", "palma", "pampa",
        "panal", "panda", "panel", "panza", "pañal", "papel", "parar", "pardo", "pared", "parte",
        "parto", "pasar", "paseo", "pasos", "pasta", "pasto", "patas", "patin", "patio", "pausa",
        "pauta", "pavor", "peaje", "pecar", "pecho", "pedal", "pedir", "pegar", "peine", "pelar",
        "pelea", "pelos", "penal", "penas", "peñon", "peral", "perla", "perno", "perro", "pesar",
        "pesca", "pesos", "peste", "piano", "picar", "picos", "pieza", "pilar", "pinta", "pinza",
        "piñon", "piojo", "pipas", "pisar", "pista", "pitar", "pixel", "pizca", "pizza", "placa",
        "plaga", "plana", "plano", "plata", "plato", "playa", "plaza", "plazo", "plena", "pleno",
        "plomo", "pluma", "pobre", "poder", "podio", "poema", "poeta", "poker", "polar", "polea",
        "polen", "pollo", "polvo", "pompa", "poner", "porra", "porta", "porte", "posar", "posta",
        "poste", "potro", "pozos", "prado", "presa", "preso", "prima", "primo", "prior", "prisa",
        "prosa", "pudor", "puede", "pujar", "pulga", "pulir", "pulpa", "pulpo", "pulso", "punta",
        "punto", "puñal", "puños", "purga", "puros", "puzle", "queda", "queja", "quema", "queso",
        "quien", "quita", "quiza", "rabia", "racha", "radar", "radio", "ramal", "ramas", "ramos",
        "rampa", "ranas", "rango", "rapaz", "rapto", "rasgo", "raspa", "raton", "raudo", "rayar",
        "rayos", "razon", "recio", "recta", "recto", "redes", "redil", "regar", "regir", "regla",
        "rehen", "reina", "reino", "relax", "reloj", "remar", "renal", "renta", "reñir", "resta",
        "resto", "retar", "retos", "retro", "reuma", "reves", "reyes", "rezar", "riada", "ricos",
        "riego", "rifle", "rigor", "rimar", "riñon", "rioja", "risas", "risco", "ritmo", "rival",
        "rizar", "rizos", "robar", "roble", "robos", "robot", "rocas", "rocio", "rodar", "rodeo",
        "rogar", "rojos", "rollo", "rombo", "ronco", "ronda", "ropas", "rosal", "rosca", "rosto",
        "rotar", "rotor", "rozar", "rubia", "rubio", "rublo", "rubor", "rudos", "rueca", "rueda",
        "ruego", "rugby", "rugir", "ruido", "ruina", "rumba", "rumbo", "rumor", "runas", "rural",
        "rutas", "saber", "sabio", "sable", "sabor", "sacar", "sacos", "sacro", "saeta", "sagaz",
        "salar", "saldo", "salir", "salon", "salsa", "salto", "salud", "salva", "salvo", "samba",
        "sanar", "santa", "santo", "sapos", "saque", "sarna", "sarro", "satin", "sauce", "sauna",
        "savia", "sazon", "secar", "secta", "sedal", "sedan", "segar", "segun", "sello", "selva",
        "semen", "senda", "senil", "señal", "señor", "sepia", "seres", "serie", "serio", "sesgo",
        "sexta", "sexto", "shock", "sidra", "siega", "siete", "sigla", "siglo", "sigma", "signo",
        "silba", "silbo", "silex", "silla", "simio", "sirga", "sismo", "sitio", "sobar", "sobra",
        "sobre", "socia", "socio", "sodio", "sofas", "sogas", "solar", "solaz", "soler", "solfa",
        "solos", "somos", "sonar", "sonda", "soñar", "sopla", "soplo", "sopor", "sorda", "sordo",
        "sorgo", "sorna", "suave", "subir", "sucia", "sucio", "sudar", "sudor", "sueca", "sueco",
        "suela", "suelo", "suena", "sueño", "suero", "suite", "suiza", "suizo", "sumar", "sumir",
        "super", "surco", "surda", "surdo", "sushi", "susto", "sutil", "swing", "tabla", "tacon",
        "tacos", "tacto", "tahur", "taiga", "tajar", "talar", "talco", "talgo", "talla", "tallo",
        "talon", "talud", "tamal", "tamiz", "tanda", "tango", "tanto", "tañer", "tapar", "tapas",
        "tapia", "tapir", "tapiz", "tapon", "tarde", "tarea", "tarot", "tarro", "tarso", "tarta",
        "tasar", "tasca", "tauro", "taxis", "taxon", "tazas", "tazon", "tebeo", "techo", "tecla",
        "tedio", "tejar", "tejas", "tejer", "tejon", "telar", "telas", "telon", "temas", "temer",
        "temor", "tempo", "tenaz", "tener", "tenia", "tenis", "tenor", "tenso", "tenue", "teñir",
        "terco", "terma", "termo", "terna", "terno", "terso", "tesar", "tesis", "tesla", "teson",
        "testa", "texto", "tiara", "tibia", "tibio", "tieso", "tifon", "tifus", "tigre", "tilde",
        "tilia", "timar", "timba", "timol", "timon", "tinas", "tinta", "tinte", "tinto", "tipos",
        "tirar", "tiron", "tiros", "tirso", "tisis", "titan", "tizas", "tizon", "tocar", "tocho",
        "todas", "todos", "togas", "toldo", "tolva", "tomar", "tomos", "tonal", "tonel", "toner",
        "tonga", "tonos", "tonta", "tonto", "topar", "topos", "toque", "torax", "tordo", "toreo",
        "toril", "torio", "torna", "torno", "toros", "torpe", "torre", "torso", "torta", "torvo",
        "tosca", "tosco", "toser", "total", "totem", "traba", "traca", "traer", "trago", "traje",
        "trama", "tramo", "trapo", "trata", "trato", "traza", "trazo", "trece", "treno", "trepa",
        "treta", "trial", "tribu", "trigo", "trina", "trino", "trios", "tripa", "tripe", "triza",
        "troje", "trola", "trono", "tropa", "tropo", "trota", "trote", "trova", "trozo", "truco",
        "trufa", "trust", "tubos", "tucan", "tufos", "tulio", "tumba", "tumbo", "tumor", "tunar",
        "tunda", "tunos", "tupir", "turba", "turbo", "turca", "turco", "turno", "turra", "tutor",
        "ubica", "ubres", "ufano", "ujier", "ultra", "ulula", "umbra", "uncir", "ungir", "unica",
        "unico", "unida", "unido", "union", "untar", "uñero", "urbes", "urdir", "urgir", "urico",
        "urnas", "usado", "usted", "usual", "usura", "utero", "uvula", "vacar", "vacas", "vacia",
        "vacio", "vacuo", "vadeo", "vados", "vagar", "vagon", "vagos", "vahos", "vaina", "valer",
        "valet", "valia", "valla", "valle", "valor", "valsa", "valse", "valva", "vamos", "vanos",
        "vapor", "varal", "varar", "varas", "varia", "vario", "variz", "varon", "vasar", "vasca",
        "vasco", "vasos", "vasta", "vasto", "vater", "vatio", "veces", "vedar", "vegas", "vejar",
        "vejez", "velar", "velas", "veliz", "vello", "velon", "velos", "veloz", "vemos", "venal",
        "venas", "venda", "venga", "venia", "venir", "venta", "venus", "veraz", "verba", "verbo",
        "verde", "verga", "verja", "vermu", "versa", "verso", "vespa", "veste", "vetar", "vetas",
        "vetos", "vezar", "viaja", "viaje", "vibra", "vicio", "vidas", "video", "vieja", "viejo",
        "viene", "vigas", "vigia", "vigor", "viles", "villa", "vinos", "viola", "virar", "virgo",
        "viril", "virus", "visar", "visir", "vison", "visor", "vista", "viste", "visto", "vital",
        "viuda", "viudo", "vivac", "vivaz", "vivez", "vivir", "vivos", "vocal", "voces", "vodka",
        "volar", "volea", "voleo", "volvo", "voraz", "votar", "votos", "vudus", "vuela", "vuelo",
        "vulgo", "vulva", "yacer", "yambo", "yarda", "yates", "yedra", "yegua", "yelmo", "yemas",
        "yendo", "yerba", "yerma", "yermo", "yerno", "yerro", "yesca", "yesos", "yihad", "yodar",
        "yogas", "yogui", "yogur", "yucas", "yugos", "yunta", "zafar", "zafia", "zafio", "zafir",
        "zafra", "zagal", "zaino", "zamba", "zambo", "zampa", "zanca", "zanco", "zanga", "zanja",
        "zapar", "zaque", "zarco", "zares", "zarpa", "zarza", "zebra", "zenit", "zocas", "zoclo",
        "zocos", "zombi", "zonal", "zonas", "zonda", "zonzo", "zopos", "zorra", "zorro", "zuavo",
        "zueco", "zumba", "zumbo", "zumos", "zuñir", "zurda", "zurdo", "zurra", "zuzar"
    };

    std::ostringstream oss;
    for (const char* w : kFallbackWords) {
        if (wordle_text::splitNormalizedLetters(w).size() == kWordleWordLength) {
            oss << w << '\n';
        }
    }
    writeFileAtomic(targetFile, oss.str());
}

void WordleStorage::migrateLegacyDailyState() const {
    const fs::path legacyPath = baseDir_ / "daily_state.cfg";
    std::error_code ec;
    if (!fs::exists(legacyPath, ec)) {
        return;
    }

    std::ifstream in(legacyPath);
    if (!in.is_open()) {
        return;
    }

    WordleDailyState legacyState;
    WordleStats legacyStats;
    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = wordle_text::trim(line);
        if (clean.empty() || clean[0] == '#') continue;
        const auto eq = clean.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = wordle_text::trim(std::string_view(clean).substr(0, eq));
        const std::string val = wordle_text::trim(std::string_view(clean).substr(eq + 1));

        if (key == "date") legacyState.date = val;
        else if (key == "language" && !val.empty()) legacyState.language = val;
        else if (key == "target_norm") legacyState.targetNorm = val;
        else if (key == "target_display") legacyState.targetDisplay = val;
        else if (key == "status") legacyState.status = val;
        else if (key == "guesses") legacyState.guesses = wordle_text::splitChar(val, ',');
        else if (key == "played") legacyStats.played = std::atoi(val.c_str());
        else if (key == "won") legacyStats.won = std::atoi(val.c_str());
        else if (key == "streak") legacyStats.streak = std::atoi(val.c_str());
        else if (key == "max_streak") legacyStats.maxStreak = std::atoi(val.c_str());
    }
    in.close();

    const std::string lang = legacyState.language.empty() ? "es" : legacyState.language;

    // Migrar estado del día si no existe aún el nuevo archivo por idioma
    if (!fs::exists(dailyStatePath(lang), ec) && !legacyState.date.empty()) {
        saveDailyState(lang, legacyState);
    }

    // Si la partida migrada ya estaba terminada y no está en history_<lang>.tsv, añadirla
    if ((legacyState.status == "won" || legacyState.status == "lost") &&
        !legacyState.targetNorm.empty()) {
        const auto existingHistory = loadHistory(lang);
        bool alreadyRecorded = false;
        for (const auto& rec : existingHistory) {
            if (rec.date == legacyState.date && rec.targetNorm == legacyState.targetNorm) {
                alreadyRecorded = true;
                break;
            }
        }
        if (!alreadyRecorded) {
            WordleMatchRecord rec;
            rec.date = legacyState.date;
            rec.language = lang;
            rec.targetNorm = legacyState.targetNorm;
            rec.targetDisplay = legacyState.targetDisplay.empty() ? legacyState.targetNorm : legacyState.targetDisplay;
            rec.won = (legacyState.status == "won");
            rec.attempts = static_cast<int>(legacyState.guesses.size());
            rec.guesses = legacyState.guesses;
            appendHistory(rec);
        }
    }

    // Preservar estadísticas si el archivo legacy tenía más victorias/partidas que el historial
    if (!fs::exists(statsPath(lang), ec)) {
        WordleStats computed = computeStatsFromHistory(loadHistory(lang));
        if (legacyStats.played > computed.played) {
            computed.played = legacyStats.played;
            computed.won = std::max(computed.won, legacyStats.won);
            computed.lost = std::max(0, computed.played - computed.won);
            computed.streak = std::max(computed.streak, legacyStats.streak);
            computed.maxStreak = std::max(computed.maxStreak, legacyStats.maxStreak);
        }
        saveStats(lang, computed);
    }

    fs::remove(legacyPath, ec);
}

std::vector<std::string> WordleStorage::availableLanguages() const {
    std::vector<std::string> langs;
    std::error_code ec;
    if (!fs::exists(langDir(), ec)) {
        return langs;
    }
    for (const auto& entry : fs::directory_iterator(langDir(), ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            langs.push_back(entry.path().stem().string());
        }
    }
    std::sort(langs.begin(), langs.end());
    return langs;
}

std::string WordleStorage::languageDisplayName(const std::string& code) {
    if (code == "es") return "Español (es)";
    if (code == "en") return "English (en)";
    if (code == "fr") return "Français (fr)";
    if (code == "de") return "Deutsch (de)";
    if (code == "it") return "Italiano (it)";
    if (code == "pt") return "Português (pt)";
    return code;
}

WordleConfig WordleStorage::loadConfig() const {
    WordleConfig cfg;
    std::ifstream in(configPath());
    if (!in.is_open()) {
        return cfg;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = wordle_text::trim(line);
        if (clean.empty() || clean[0] == '#') continue;
        const auto eq = clean.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = wordle_text::trim(std::string_view(clean).substr(0, eq));
        const std::string val = wordle_text::trim(std::string_view(clean).substr(eq + 1));
        if (key == "language" && !val.empty()) {
            cfg.language = val;
        } else if (key == "daily_limit") {
            cfg.dailyLimit = (val == "true" || val == "1" || val == "on" || val == "si");
        }
    }
    return cfg;
}

bool WordleStorage::saveConfig(const WordleConfig& config) const {
    std::ostringstream oss;
    oss << "# Configuracion de Wordle (Cbita)\n"
        << "language=" << config.language << '\n'
        << "daily_limit=" << (config.dailyLimit ? "true" : "false") << '\n';
    return writeFileAtomic(configPath(), oss.str());
}

std::vector<WordEntry> WordleStorage::loadDictionary(const std::string& lang) const {
    std::vector<WordEntry> entries;
    std::unordered_set<std::string> seen;

    std::ifstream in(langDir() / (lang + ".txt"));
    if (!in.is_open()) {
        return entries;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string original = wordle_text::trim(line);
        if (original.empty() || original[0] == '#') continue;
        const auto letters = wordle_text::splitNormalizedLetters(original);
        if (static_cast<int>(letters.size()) != kWordleWordLength) continue;
        const std::string norm = wordle_text::joinLetters(letters);
        if (seen.insert(norm).second) {
            entries.push_back(WordEntry{norm, original});
        }
    }

    return entries;
}

std::unordered_set<std::string> WordleStorage::loadUsedWords(const std::string& lang) const {
    std::unordered_set<std::string> used;
    std::ifstream in(usedWordsPath(lang));
    if (!in.is_open()) {
        return used;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = wordle_text::trim(line);
        if (clean.empty() || clean[0] == '#') continue;
        std::istringstream iss(clean);
        std::string first;
        std::string second;
        iss >> first;
        if (iss >> second) {
            used.insert(wordle_text::normalizeWord(second));
        } else {
            used.insert(wordle_text::normalizeWord(first));
        }
    }
    return used;
}

bool WordleStorage::appendUsedWord(const std::string& lang,
                                   const std::string& date,
                                   const WordEntry& entry) const {
    std::error_code ec;
    fs::create_directories(baseDir_, ec);

    std::ofstream out(usedWordsPath(lang), std::ios::app);
    if (!out.is_open()) {
        return false;
    }
    out << date << ' ' << entry.normalized << ' ' << entry.original << '\n';
    out.flush();
    return out.good();
}

bool WordleStorage::clearUsedWords(const std::string& lang) const {
    return writeFileAtomic(usedWordsPath(lang), "");
}

std::vector<WordleMatchRecord> WordleStorage::loadHistory(const std::string& lang) const {
    std::vector<WordleMatchRecord> records;
    std::ifstream in(historyPath(lang));
    if (!in.is_open()) {
        return records;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = wordle_text::trim(line);
        if (clean.empty() || clean[0] == '#') continue;
        const auto cols = wordle_text::splitChar(clean, '\t');
        if (cols.size() < 5) continue;

        WordleMatchRecord rec;
        rec.date = cols[0];
        rec.language = lang;
        rec.targetNorm = cols[1];
        rec.targetDisplay = cols[2];
        rec.won = (cols[3] == "won");
        rec.attempts = std::atoi(cols[4].c_str());
        if (cols.size() >= 6) {
            rec.guesses = wordle_text::splitChar(cols[5], ',');
        }
        records.push_back(std::move(rec));
    }
    return records;
}

bool WordleStorage::appendHistory(const WordleMatchRecord& record) const {
    std::error_code ec;
    fs::create_directories(baseDir_, ec);

    const fs::path path = historyPath(record.language);
    const bool needsHeader = !fs::exists(path, ec) || fs::file_size(path, ec) == 0;

    std::ofstream out(path, std::ios::app);
    if (!out.is_open()) {
        return false;
    }
    if (needsHeader) {
        out << "# date\ttarget_norm\ttarget_display\tresult\tattempts\tguesses\n";
    }
    out << record.date << '\t'
        << record.targetNorm << '\t'
        << record.targetDisplay << '\t'
        << (record.won ? "won" : "lost") << '\t'
        << record.attempts << '\t'
        << wordle_text::joinChar(record.guesses, ',') << '\n';
    out.flush();
    return out.good();
}

WordleStats WordleStorage::computeStatsFromHistory(const std::vector<WordleMatchRecord>& history) {
    WordleStats st;
    for (const auto& rec : history) {
        st.played += 1;
        st.lastDate = rec.date;
        if (rec.won) {
            st.won += 1;
            st.streak += 1;
            st.maxStreak = std::max(st.maxStreak, st.streak);
            if (rec.attempts >= 1 && rec.attempts <= kWordleMaxAttempts) {
                st.distribution[static_cast<std::size_t>(rec.attempts - 1)] += 1;
            }
        } else {
            st.lost += 1;
            st.streak = 0;
        }
    }
    return st;
}

WordleStats WordleStorage::loadStats(const std::string& lang) const {
    const auto history = loadHistory(lang);
    const WordleStats fromHistory = computeStatsFromHistory(history);

    WordleStats fromFile;
    std::ifstream in(statsPath(lang));
    if (!in.is_open()) {
        return fromHistory;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = wordle_text::trim(line);
        if (clean.empty() || clean[0] == '#') continue;
        const auto eq = clean.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = wordle_text::trim(std::string_view(clean).substr(0, eq));
        const std::string val = wordle_text::trim(std::string_view(clean).substr(eq + 1));

        if (key == "played") fromFile.played = std::atoi(val.c_str());
        else if (key == "won") fromFile.won = std::atoi(val.c_str());
        else if (key == "lost") fromFile.lost = std::atoi(val.c_str());
        else if (key == "streak") fromFile.streak = std::atoi(val.c_str());
        else if (key == "max_streak") fromFile.maxStreak = std::atoi(val.c_str());
        else if (key == "last_date") fromFile.lastDate = val;
        else if (key.rfind("dist_", 0) == 0 && key.size() == 6) {
            const int idx = (key[5] - '1');
            if (idx >= 0 && idx < kWordleMaxAttempts) {
                fromFile.distribution[static_cast<std::size_t>(idx)] = std::atoi(val.c_str());
            }
        }
    }

    // Si el historial tiene igual o más partidas, el historial es la fuente de verdad exacta
    if (fromHistory.played >= fromFile.played) {
        return fromHistory;
    }
    return fromFile;
}

bool WordleStorage::saveStats(const std::string& lang, const WordleStats& stats) const {
    std::ostringstream oss;
    oss << "# Estadisticas acumuladas de Wordle (" << lang << ")\n"
        << "played=" << stats.played << '\n'
        << "won=" << stats.won << '\n'
        << "lost=" << stats.lost << '\n'
        << "streak=" << stats.streak << '\n'
        << "max_streak=" << stats.maxStreak << '\n'
        << "last_date=" << stats.lastDate << '\n';
    for (int i = 0; i < kWordleMaxAttempts; ++i) {
        oss << "dist_" << (i + 1) << "=" << stats.distribution[static_cast<std::size_t>(i)] << '\n';
    }
    return writeFileAtomic(statsPath(lang), oss.str());
}

WordleStats WordleStorage::recordFinishedMatch(const WordleMatchRecord& record) const {
    // Leer estado previo antes de añadir al historial
    const auto existing = loadHistory(record.language);
    const WordleStats prevStats = loadStats(record.language);
    const bool hasLegacyOffset = prevStats.played > static_cast<int>(existing.size());

    // Evitar duplicados si la última entrada ya coincide exactamente
    bool duplicate = false;
    if (!existing.empty()) {
        const auto& last = existing.back();
        if (last.date == record.date &&
            last.targetNorm == record.targetNorm &&
            last.won == record.won &&
            last.guesses == record.guesses) {
            duplicate = true;
        }
    }

    if (!duplicate) {
        appendHistory(record);
    }

    WordleStats updated = computeStatsFromHistory(loadHistory(record.language));
    if (!duplicate && hasLegacyOffset) {
        updated = prevStats;
        updated.played += 1;
        updated.won += record.won ? 1 : 0;
        updated.lost += record.won ? 0 : 1;
        updated.streak = record.won ? (prevStats.streak + 1) : 0;
        updated.maxStreak = std::max(prevStats.maxStreak, updated.streak);
        updated.lastDate = record.date;
        if (record.won && record.attempts >= 1 && record.attempts <= kWordleMaxAttempts) {
            updated.distribution[static_cast<std::size_t>(record.attempts - 1)] += 1;
        }
    }

    saveStats(record.language, updated);
    return updated;
}

WordleDailyState WordleStorage::loadDailyState(const std::string& lang) const {
    WordleDailyState state;
    state.language = lang;

    std::ifstream in(dailyStatePath(lang));
    if (!in.is_open()) {
        return state;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = wordle_text::trim(line);
        if (clean.empty() || clean[0] == '#') continue;
        const auto eq = clean.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = wordle_text::trim(std::string_view(clean).substr(0, eq));
        const std::string val = wordle_text::trim(std::string_view(clean).substr(eq + 1));

        if (key == "date") state.date = val;
        else if (key == "language" && !val.empty()) state.language = val;
        else if (key == "target_norm") state.targetNorm = val;
        else if (key == "target_display") state.targetDisplay = val;
        else if (key == "status") state.status = val;
        else if (key == "guesses") state.guesses = wordle_text::splitChar(val, ',');
    }
    return state;
}

bool WordleStorage::saveDailyState(const std::string& lang, const WordleDailyState& state) const {
    std::ostringstream oss;
    oss << "# Estado de la partida del dia (" << lang << ")\n"
        << "date=" << state.date << '\n'
        << "language=" << lang << '\n'
        << "target_norm=" << state.targetNorm << '\n'
        << "target_display=" << state.targetDisplay << '\n'
        << "status=" << state.status << '\n'
        << "guesses=" << wordle_text::joinChar(state.guesses, ',') << '\n';
    return writeFileAtomic(dailyStatePath(lang), oss.str());
}

} // namespace cbita::games
