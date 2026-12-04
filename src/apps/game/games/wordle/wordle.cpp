#include "games/wordle/wordle.hpp"

#include "utils/exeInfo.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace cbita::games {

namespace fs = std::filesystem;

namespace wordle_text {

namespace {

std::string normalizeSingleCodepoint(uint32_t cp) {
    // ASCII a-z / A-Z
    if (cp >= 'a' && cp <= 'z') {
        return std::string(1, static_cast<char>(cp - 'a' + 'A'));
    }
    if (cp >= 'A' && cp <= 'Z') {
        return std::string(1, static_cast<char>(cp));
    }

    // Vocales acentuadas y diéresis -> vocal base en mayúscula
    switch (cp) {
        case 0x00E1: case 0x00C1: case 0x00E0: case 0x00C0: case 0x00E4: case 0x00C4:
            return "A";
        case 0x00E9: case 0x00C9: case 0x00E8: case 0x00C8: case 0x00EB: case 0x00CB:
            return "E";
        case 0x00ED: case 0x00CD: case 0x00EC: case 0x00CC: case 0x00EF: case 0x00CF:
            return "I";
        case 0x00F3: case 0x00D3: case 0x00F2: case 0x00D2: case 0x00F6: case 0x00D6:
            return "O";
        case 0x00FA: case 0x00DA: case 0x00F9: case 0x00D9: case 0x00FC: case 0x00DC:
            return "U";
        case 0x00F1: case 0x00D1: // ñ / Ñ se conserva como letra propia del español
            return "Ñ";
        default:
            return {};
    }
}

std::string upperSingleCodepoint(uint32_t cp, const std::string& originalBytes) {
    if (cp >= 'a' && cp <= 'z') {
        return std::string(1, static_cast<char>(cp - 'a' + 'A'));
    }
    switch (cp) {
        case 0x00E1: return "Á";
        case 0x00E9: return "É";
        case 0x00ED: return "Í";
        case 0x00F3: return "Ó";
        case 0x00FA: return "Ú";
        case 0x00FC: return "Ü";
        case 0x00F1: return "Ñ";
        default:     return originalBytes;
    }
}

} // namespace

std::vector<std::string> splitNormalizedLetters(std::string_view input) {
    std::vector<std::string> letters;
    for (const auto& glyph : cbitui::string_utils::decodeUtf8(input)) {
        std::string norm = normalizeSingleCodepoint(glyph.codepoint);
        if (!norm.empty()) {
            letters.push_back(std::move(norm));
        }
    }
    return letters;
}

std::string normalizeWord(std::string_view input) {
    std::string out;
    for (const auto& letter : splitNormalizedLetters(input)) {
        out += letter;
    }
    return out;
}

std::string toUpperUtf8(std::string_view input) {
    std::string out;
    for (const auto& glyph : cbitui::string_utils::decodeUtf8(input)) {
        out += upperSingleCodepoint(glyph.codepoint, glyph.bytes);
    }
    return out;
}

std::string currentDateIso() {
    const std::time_t now = std::time(nullptr);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&localTm, "%Y-%m-%d");
    return oss.str();
}

} // namespace wordle_text

namespace {

std::string trim(std::string_view sv) {
    std::size_t start = 0;
    while (start < sv.size() && (sv[start] == ' ' || sv[start] == '\t' || sv[start] == '\r' || sv[start] == '\n')) {
        ++start;
    }
    std::size_t end = sv.size();
    while (end > start && (sv[end - 1] == ' ' || sv[end - 1] == '\t' || sv[end - 1] == '\r' || sv[end - 1] == '\n')) {
        --end;
    }
    return std::string(sv.substr(start, end - start));
}

std::vector<std::string> splitComma(const std::string& text) {
    std::vector<std::string> out;
    if (text.empty()) {
        return out;
    }
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto pos = text.find(',', start);
        const std::string item = trim(pos == std::string::npos
                                          ? std::string_view(text).substr(start)
                                          : std::string_view(text).substr(start, pos - start));
        if (!item.empty()) {
            out.push_back(item);
        }
        if (pos == std::string::npos) {
            break;
        }
        start = pos + 1;
    }
    return out;
}

std::string joinComma(const std::vector<std::string>& items) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) out += ',';
        out += items[i];
    }
    return out;
}

std::string joinLetters(const std::vector<std::string>& letters) {
    std::string out;
    for (const auto& l : letters) {
        out += l;
    }
    return out;
}

} // namespace

// ============================================================================
// WordleStorage
// ============================================================================

WordleStorage::WordleStorage(fs::path baseDir)
    : baseDir_(baseDir.empty() ? defaultBaseDir() : std::move(baseDir)) {}

fs::path WordleStorage::defaultBaseDir() {
    return Utils::obtenerCarpetaMadre() / "assets" / "wordle";
}

fs::path WordleStorage::usedWordsPath(const std::string& lang) const {
    return baseDir_ / ("used_words_" + lang + ".txt");
}

bool WordleStorage::ensureInitialized() {
    std::error_code ec;
    fs::create_directories(langDir(), ec);
    if (ec) {
        return false;
    }

    syncBundledLanguages();

    // Garantizar al menos el diccionario español aunque falten los fuentes
    const fs::path esPath = langDir() / "es.txt";
    if (!fs::exists(esPath)) {
        writeFallbackSpanishDictionary(esPath);
    }

    // Crear config.cfg con valores por defecto si no existe
    if (!fs::exists(configPath())) {
        saveConfig(WordleConfig{});
    }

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
        "abeja", "abril", "abrir", "acero", "actor", "aguaa", "aguja", "ahora", "amigo", "ancho",
        "andar", "angel", "animo", "antes", "apoyo", "arbol", "arena", "armas", "aroma", "arroz",
        "asado", "astro", "atras", "autor", "avion", "aviso", "ayuda", "azote", "bahia", "baile",
        "bajar", "balon", "banco", "banda", "barco", "barra", "barro", "basta", "beber", "bello",
        "besos", "bicho", "blusa", "bocas", "bodas", "bolsa", "bomba", "borde", "botas", "boton",
        "bravo", "brazo", "breve", "brisa", "broma", "brote", "bruja", "bruto", "bueno", "burla",
        "busca", "cable", "cabra", "cacao", "caida", "cajas", "caldo", "calle", "calma", "calor",
        "calvo", "camas", "campo", "canal", "canas", "canto", "caoba", "capaz", "caras", "carga",
        "cargo", "carne", "carro", "carta", "casas", "casco", "casos", "cauce", "causa", "cazar",
        "cebra", "ceder", "cejas", "celda", "celos", "cenar", "censo", "cerca", "cerco", "cerdo",
        "cerro", "cesar", "cesta", "chica", "chico", "chile", "chino", "chivo", "choca", "chulo",
        "ciclo", "ciego", "cielo", "cifra", "cinco", "cinta", "circo", "cisne", "citar", "civil",
        "clara", "claro", "clase", "clave", "clavo", "clima", "cloro", "cobre", "coche", "codas",
        "coger", "cojin", "colar", "colmo", "color", "comba", "comer", "comun", "conde", "copas",
        "copia", "coral", "coros", "corre", "corte", "corto", "cosas", "coser", "costa", "costo",
        "crane", "crear", "crece", "credo", "creer", "crema", "crias", "cruce", "crudo", "cruel",
        "cuajo", "cuart", "cubos", "cubre", "cuero", "cueva", "cuida", "culpa", "culto", "cuota",
        "curar", "curso", "curva", "cutis", "dador", "dados", "damas", "danza", "dañar", "datos",
        "deber", "debil", "decir", "dedos", "dejar", "denso", "desde", "deseo", "diana", "dicha",
        "dicho", "dieta", "digno", "dique", "disco", "doble", "docil", "docto", "dogma", "dolar",
        "doler", "dolor", "domar", "donar", "donde", "dorar", "dosis", "dotar", "drama", "droga",
        "ducha", "dudar", "dudas", "duelo", "dueto", "dulce", "dupla", "duque", "durar", "duros",
        "ebano", "echar", "edita", "elote", "enano", "enero", "enojo", "entra", "entre", "envio",
        "epica", "epico", "epoca", "equis", "error", "esnob", "espia", "estar", "estas", "ester",
        "estos", "etapa", "etica", "etico", "etnia", "euros", "evita", "exige", "exito", "extra",
        "facha", "facil", "faena", "fajar", "falda", "falla", "fallo", "falsa", "falso", "falta",
        "fango", "farol", "farsa", "fatal", "fauna", "favor", "fecha", "feliz", "femur", "fenix",
        "feria", "feroz", "ferry", "fetal", "feudo", "fibra", "ficha", "fideo", "fiera", "fiero",
        "fijar", "filas", "filme", "final", "finca", "finos", "finta", "firma", "firme", "flaco",
        "flama", "flash", "fleco", "flojo", "flora", "flota", "flote", "fluir", "flujo", "fobia",
        "focal", "focos", "fogon", "folio", "fondo", "forja", "forma", "forro", "fosil", "fotos",
        "frase", "freno", "fresa", "frios", "frito", "fruta", "fruto", "fuego", "fuera", "fuero",
        "fugar", "fugas", "fumar", "funda", "furia", "furor", "fusil", "gafas", "gaita", "galan",
        "gales", "galgo", "gallo", "gamas", "ganar", "ganas", "ganso", "garbo", "garra", "garza",
        "gases", "gasto", "gatas", "gatos", "gemir", "genio", "gente", "gesto", "girar", "giros",
        "globo", "glosa", "gnomo", "gofre", "goles", "golfo", "golpe", "gomas", "gorda", "gordo",
        "gorra", "gorro", "gotas", "goteo", "gozar", "graba", "grada", "grado", "gramo", "grana",
        "grano", "grasa", "graso", "grata", "grato", "grava", "grave", "greca", "grifo", "grito",
        "groso", "gruas", "grupo", "gruta", "guapa", "guapo", "guasa", "guiar", "guion", "guisa",
        "guiso", "gulas", "gusto", "haber", "habil", "habla", "hacer", "hacha", "hacia", "hadas",
        "halar", "halla", "hampa", "harta", "harto", "hasta", "hayas", "hebra", "hecho", "heder",
        "helar", "helio", "henar", "herir", "heroe", "hielo", "hiena", "higos", "hijas", "hijos",
        "hilar", "hilos", "himno", "hinca", "hipar", "hitos", "hobby", "hogar", "hojas", "hongo",
        "honor", "honra", "horas", "horca", "horma", "horno", "hotel", "hoyos", "hueco", "huela",
        "huele", "hueso", "hueva", "huevo", "huida", "huido", "huira", "hules", "human", "humos",
        "humor", "hunde", "huron", "hurto", "husmo", "icono", "ideal", "idear", "ideas", "idolo",
        "igual", "ileso", "iluso", "impar", "impio", "india", "indio", "ingle", "islas", "istmo",
        "jabon", "jadeo", "jalar", "jaleo", "jamon", "jaque", "jarra", "jarro", "jaula", "jefas",
        "jefes", "jerga", "joven", "joyas", "judia", "judio", "juego", "jueza", "jugar", "jugos",
        "julio", "junco", "junio", "junta", "junto", "jurar", "justa", "justo", "juzga", "karma",
        "kebab", "kilos", "koala", "labia", "labio", "labor", "lacra", "lados", "ladra", "lagar",
        "lagos", "laico", "lamer", "lanas", "lance", "lanza", "lapiz", "lapso", "larga", "largo",
        "larva", "laser", "latas", "latir", "laudo", "lavar", "laxar", "lazos", "leche", "lecho",
        "legal", "legar", "legua", "leido", "lejos", "lemas", "lenta", "lente", "lento", "leona",
        "lepra", "lerdo", "letal", "letra", "levar", "leves", "leyes", "liado", "liana", "libar",
        "libra", "libre", "libro", "licor", "lider", "lidio", "ligar", "ligas", "lijar", "lilas",
        "limar", "limas", "limbo", "limon", "linda", "linde", "lindo", "linea", "linfa", "linoo",
        "lioso", "liras", "lirio", "liron", "lisas", "lisos", "lista", "listo", "litro", "llaga",
        "llama", "llano", "llave", "llega", "llena", "lleno", "lleva", "llora", "lloro", "lobby",
        "lobos", "local", "locas", "locos", "locro", "lodos", "logia", "logra", "logro", "lomas",
        "lomos", "lonas", "lonja", "loros", "losas", "lotes", "lozas", "luces", "lucha", "lucir",
        "lucro", "luego", "lugar", "lujos", "lumen", "lunar", "lunas", "lunes", "lupas", "lutos",
        "luzca", "macho", "macro", "madre", "mafia", "magia", "magma", "magna", "magno", "magos",
        "magra", "magro", "majar", "malas", "males", "malla", "malos", "malta", "malva", "mamar",
        "mambo", "mamey", "mamut", "manar", "manco", "manda", "mando", "manga", "mango", "mania",
        "manos", "mansa", "manso", "manta", "manto", "mapas", "marca", "marco", "marea", "mareo",
        "mares", "marra", "marte", "marzo", "masas", "masia", "matar", "mates", "matiz", "maton",
        "maula", "mayor", "mazas", "mazos", "meada", "mecer", "mecha", "media", "medio", "medir",
        "medra", "mejor", "melar", "melas", "mella", "melon", "memos", "menas", "menda", "menor",
        "menos", "menta", "mente", "menus", "merca", "merma", "mesas", "meses", "meson", "metal",
        "metas", "meter", "metro", "mezzo", "miado", "micas", "micho", "micro", "miedo", "miela",
        "miels", "migas", "mijas", "milan", "miles", "milla", "mimar", "mimos", "minar", "minas",
        "minga", "minio", "miope", "mirar", "miras", "mirlo", "miron", "misas", "misil", "misma",
        "mismo", "mitad", "mitin", "mitos", "mitra", "mixta", "mixto", "mojar", "mojon", "molar",
        "molas", "molde", "moler", "molla", "molon", "momia", "monas", "monda", "mondo", "monja",
        "monje", "monos", "monta", "monte", "monto", "moñas", "moños", "moral", "morar", "moras",
        "morbo", "morir", "moros", "morra", "morro", "morsa", "morse", "mosca", "mosco", "mosto",
        "motas", "motel", "motin", "motor", "motos", "mover", "movil", "mozas", "mozos", "mucha",
        "mucho", "mudar", "mudas", "mudos", "muego", "muela", "muere", "mueve", "mufas", "mugir",
        "mugre", "mujer", "mulas", "mulos", "multa", "mundo", "muñir", "mural", "murar", "muros",
        "musas", "musgo", "muslo", "mutar", "mutis", "mutua", "mutuo", "nacer", "nacho", "nacre",
        "nadar", "nadie", "nafta", "naipe", "nalga", "nanas", "napia", "narco", "nardo", "nariz",
        "narra", "nasal", "natas", "natio", "nauta", "naval", "naves", "navio", "necia", "necio",
        "negar", "negra", "negro", "nenas", "nenes", "nepes", "neron", "nesga", "netas", "netos",
        "neuma", "nevar", "nevus", "nexos", "niara", "nicho", "nicle", "nidal", "nidia", "nidio",
        "nidos", "niega", "nieto", "nieva", "nieve", "nigua", "nilad", "nilon", "nimbo", "nimia",
        "nimio", "ninfa", "ninfo", "ninja", "ninot", "niñas", "niñez", "niños", "nioto", "nipis",
        "nipon", "niple", "nipos", "niqui", "niste", "nitor", "nitra", "nitre", "nitro", "nival",
        "nivel", "niveo", "nixte", "nobel", "noble", "noche", "nocir", "nocla", "nodal", "nodos",
        "noema", "nogal", "nolit", "nomas", "nomon", "nones", "nonio", "nopal", "noque", "noray",
        "noria", "norma", "norte", "notar", "notas", "notro", "noval", "novar", "novel", "novia",
        "novio", "nubes", "nubil", "nubio", "nubla", "nublo", "nucas", "nuche", "nucir", "nudas",
        "nudos", "nuera", "nuesa", "nueso", "nueva", "nueve", "nuevo", "nueza", "nulas", "nulos",
        "numen", "nunca", "nutra", "nutre", "nutri", "nutro", "ñandu", "ñaque", "ñatos", "ñoñas",
        "ñoñez", "ñoños", "oasis", "obeso", "obice", "obito", "oblea", "obolo", "obrar", "obras",
        "obron", "obsta", "obste", "obsto", "obten", "obues", "obvia", "obvie", "obvio", "ocapi",
        "ocaso", "ocelo", "ocena", "ociar", "ocios", "ocles", "oclui", "ocote", "ocrey", "ocres",
        "octal", "octav", "ocuje", "oculo", "ocume", "ocumo", "ocupa", "ocupe", "ocupo", "odeon",
        "odiar", "odios", "oeste", "ofita", "ogaño", "ogros", "ohmio", "oible", "oidio", "oidor",
        "oidos", "oigan", "oigas", "oimos", "oiran", "oiras", "oiria", "oislo", "oiste", "ojala",
        "ojale", "ojalo", "ojear", "ojeos", "ojera", "ojete", "ojito", "ojiva", "ojosa", "ojoso",
        "ojota", "ojuda", "ojudo", "okapi", "okupa", "olaes", "olaje", "olayo", "olear", "oleos",
        "olera", "olere", "olero", "olian", "olias", "olida", "olido", "olios", "oliva", "olive",
        "olivo", "ollao", "ollar", "ollas", "olmas", "olmos", "olote", "olura", "omani", "omaso",
        "omega", "omero", "omeya", "omina", "omine", "omino", "omisa", "omiso", "omita", "omite",
        "omiti", "omito", "omota", "omoto", "oncea", "oncee", "onceo", "onces", "ondas", "ondea",
        "ondee", "ondeo", "ondra", "onice", "onoto", "opaca", "opaco", "opada", "opado", "opalo",
        "opera", "opere", "opero", "opila", "opile", "opilo", "opima", "opimo", "opina", "opine",
        "opino", "opios", "opone", "optar", "optas", "opten", "optes", "opuse", "opuso", "oraba",
        "orada", "orado", "orais", "oraje", "orale", "orara", "orare", "orase", "orate", "orbes",
        "orcas", "orcen", "orces", "orcos", "orden", "orear", "oreas", "oreen", "orees", "oreja",
        "oreos", "orero", "orfos", "orfre", "orgia", "oribe", "orina", "orine", "orino", "oriol",
        "orive", "orlar", "orlas", "orlen", "orles", "orlon", "ornan", "ornar", "ornas", "ornen",
        "ornes", "oroya", "oruga", "orujo", "orzar", "orzas", "osaba", "osada", "osado", "osais",
        "osara", "osare", "osase", "oscar", "oscos", "osear", "oseas", "oseen", "osees", "oseos",
        "osera", "osero", "oseta", "osmio", "ososa", "ososo", "ostas", "ostia", "ostra", "ostro",
        "osuda", "osudo", "osuna", "osuno", "otate", "otear", "oteas", "oteen", "otees", "otero",
        "otila", "otile", "otilo", "otoba", "otoca", "otorg", "otras", "otros", "ovaba", "ovada",
        "ovado", "ovais", "ovala", "ovale", "ovalo", "ovara", "ovare", "ovase", "oveja", "ovejo",
        "overa", "overo", "ovido", "ovina", "ovino", "ovnis", "ovolo", "ovosa", "ovoso", "ovula",
        "ovule", "ovulo", "oxear", "oxeas", "oxeen", "oxees", "oxida", "oxide", "oxido", "oyera",
        "oyere", "oyese", "ozena", "ozona", "ozono", "pacer", "pacha", "pacho", "pacto", "padre",
        "pagar", "pagas", "pagos", "paila", "pajar", "pajas", "palas", "palco", "palia", "palma",
        "palmo", "palos", "palpa", "palpo", "palta", "palto", "pampa", "panal", "panas", "panda",
        "pando", "panel", "panes", "panga", "panza", "pañal", "paños", "papal", "papar", "papas",
        "papel", "papos", "parar", "paras", "parca", "parce", "parco", "parda", "pardo", "pared",
        "pares", "pargo", "paria", "pario", "parir", "parka", "parla", "parlo", "parne", "paros",
        "parpa", "parra", "parro", "parte", "parto", "parva", "parvo", "pasar", "pasas", "pasco",
        "paseo", "pases", "pasma", "pasmo", "pasos", "pasta", "paste", "pasto", "patan", "patas",
        "pateo", "pates", "patin", "patio", "paton", "patos", "pausa", "pauta", "pauto", "pavas",
        "paves", "pavia", "pavon", "pavor", "pavos", "payar", "payas", "payos", "pazos", "peaje",
        "peana", "pebre", "pecar", "pecas", "pecha", "peche", "pecho", "pecio", "pedal", "pedir",
        "pedos", "pedro", "pegar", "pegas", "pegon", "pegos", "pegue", "peina", "peine", "peino",
        "pejes", "pelar", "pelas", "pelde", "pelea", "pelee", "peleo", "pelis", "pella", "pello",
        "pelma", "pelon", "pelos", "pelta", "pelvi", "pemon", "penal", "penar", "penas", "penca",
        "penco", "penda", "pende", "pendi", "pendo", "penen", "penes", "penol", "peñas", "peñol",
        "peñon", "peona", "peons", "peora", "pepas", "pepes", "pepla", "peplo", "pepon", "pepus",
        "peral", "peras", "perca", "perdi", "perla", "perle", "perlo", "perna", "perno", "perol",
        "perra", "perro", "persa", "perta", "pesar", "pesas", "pesca", "pesce", "pesco", "pesen",
        "peses", "pesga", "pesgo", "pesia", "pesor", "pesos", "peste", "pesto", "petar", "petas",
        "peten", "petes", "petos", "petra", "peuco", "peumo", "pezon", "piada", "piado", "piafa",
        "piafe", "piafo", "piais", "piala", "piale", "pialo", "piano", "piara", "piare", "piase",
        "pibil", "pical", "pican", "picar", "picas", "picea", "piceo", "picha", "piche", "pichi",
        "picho", "picon", "picor", "picos", "picuy", "pidan", "pidas", "piden", "pides", "pidio",
        "pidon", "pieis", "piejo", "pieza", "pifas", "pifia", "pifie", "pifio", "pigra", "pigre",
        "pigro", "pigua", "pihua", "pijas", "pijes", "pijin", "pijos", "pijul", "pijuy", "pilan",
        "pilar", "pilas", "pilca", "pilen", "pileo", "piles", "pilla", "pille", "pillo", "pilme",
        "pilon", "pinal", "pinar", "pinas", "pince", "pindo", "pinga", "pingo", "pinna", "pinol",
        "pinos", "pinta", "pinte", "pinto", "pinza", "pinzo", "piñal", "piñas", "piñen", "piñon",
        "piojo", "piola", "piole", "piolo", "piona", "pipan", "pipar", "pipas", "pipen", "pipes",
        "pipia", "pipie", "pipil", "pipio", "pipis", "pipon", "pique", "piral", "piran", "pirar",
        "piras", "pirca", "pirco", "piren", "pires", "pirla", "piron", "piros", "pirra", "pirre",
        "pirri", "pirro", "pirul", "pisan", "pisar", "pisas", "pisca", "pisco", "pisen", "pises",
        "pison", "pisos", "pispa", "pispe", "pispo", "pista", "piste", "pisto", "pitan", "pitao",
        "pitar", "pitas", "pitea", "pitee", "piten", "piteo", "pites", "pitia", "pitio", "piton",
        "pitos", "piula", "piule", "piulo", "piune", "piure", "pivot", "pixel", "pizca", "pizco",
        "pizza", "placa", "place", "placi", "placo", "plaga", "plago", "plana", "plano", "plata",
        "plato", "platy", "playa", "playe", "playo", "plaza", "plazo", "plebe", "pleca", "plena",
        "pleno", "pleon", "plepa", "plexo", "plica", "plisa", "plise", "pliso", "ploma", "plome",
        "plomo", "plugo", "pluma", "pobla", "poble", "poblo", "pobos", "pobra", "pobre", "pocha",
        "poche", "pocho", "pocas", "pocos", "podal", "podan", "podar", "podas", "poded", "poden",
        "poder", "podes", "podia", "podio", "podon", "podra", "podre", "poema", "poeta", "poino",
        "poisa", "poise", "poker", "polar", "polca", "polco", "polea", "polen", "poleo", "polex",
        "polin", "polio", "polir", "polis", "polka", "polla", "pollo", "polos", "polvo", "pomar",
        "pomas", "pompa", "pompi", "pompo", "ponci", "ponen", "poner", "pones", "poney", "ponga",
        "pongo", "ponia", "ponis", "ponto", "popan", "popar", "popas", "popel", "popen", "popes",
        "poppa", "poppi", "porca", "porco", "porga", "porgo", "porno", "poros", "porra", "porro",
        "porta", "porte", "porto", "posan", "posar", "posas", "posca", "posea", "posee", "posei",
        "posen", "poseo", "poses", "posma", "posmo", "poson", "posos", "posta", "poste", "potan",
        "potar", "potas", "poten", "potes", "potra", "potro", "poyan", "poyar", "poyas", "poyen",
        "poyes", "poyos", "pozal", "pozas", "pozol", "pozos", "prado", "prana", "prava", "pravo",
        "praza", "prear", "preas", "preda", "preña", "preñe", "preño", "presa", "presi", "preso",
        "prest", "preve", "previ", "prima", "prime", "primo", "prion", "prior", "prisa", "priva",
        "prive", "privo", "proal", "proas", "proba", "probe", "probo", "proco", "proel", "profa",
        "profe", "prois", "proiz", "prole", "prona", "prono", "prora", "prosa", "pruna", "pruno",
        "psoas", "puaba", "puada", "puado", "puais", "puara", "puare", "puase", "puber", "pubes",
        "pubis", "pucha", "pucho", "pucia", "pudin", "pudio", "pudir", "pudor", "pudra", "pudre",
        "pudri", "pudro", "pueda", "puede", "puedo", "pueis", "pugil", "pugna", "pugne", "pugno",
        "pujan", "pujar", "pujas", "pujen", "pujes", "pujos", "pulan", "pulas", "pulen", "pules",
        "pulga", "pulia", "pulid", "pulio", "pulir", "pulis", "pulla", "pulle", "pullo", "pulpa",
        "pulpo", "pulsa", "pulse", "pulso", "pumba", "punan", "punar", "punas", "punce", "punen",
        "punes", "punga", "punge", "pungi", "punia", "punid", "punio", "punir", "punis", "punja",
        "punjo", "punki", "punks", "punta", "punte", "punto", "punza", "punzo", "puñal", "puñar",
        "puñir", "puños", "pupan", "pupar", "pupas", "pupen", "pupes", "pupus", "puras", "purea",
        "puree", "pureo", "pures", "purga", "purgo", "purin", "puros", "purra", "purre", "purri",
        "purro", "puses", "puspa", "puspo", "putal", "putas", "putea", "putee", "puteo", "puton",
        "putos", "puyan", "puyar", "puyas", "puyen", "puyes", "puyon", "puyos", "puzle", "puzol",
        "queco", "queda", "quede", "quedo", "queja", "queje", "quejo", "quema", "queme", "quemi",
        "quemo", "quena", "quepa", "quepi", "quepo", "quera", "quero", "queso", "quien", "quier",
        "quijo", "quila", "quilo", "quima", "quimo", "quina", "quino", "quiña", "quiñe", "quiño",
        "quipa", "quipu", "quisa", "quise", "quiso", "quita", "quite", "quito", "quitu", "quivi",
        "quiza", "rabal", "rabas", "rabea", "rabee", "rabeo", "rabia", "rabie", "rabil", "rabio",
        "rabis", "rabon", "rabos", "racea", "racee", "racel", "raceo", "racha", "rache", "racho",
        "racor", "radal", "radar", "radas", "radia", "radie", "radio", "radon", "raera", "raere",
        "rafal", "rafas", "rafea", "rafee", "rafeo", "rafes", "rafez", "rafia", "ragua", "rahez",
        "raian", "raias", "raice", "raida", "raido", "raiga", "raigo", "raijo", "rajan", "rajar",
        "rajas", "rajen", "rajes", "rajon", "ralba", "ralbe", "ralbo", "ralea", "ralee", "raleo",
        "ralla", "ralle", "rallo", "rally", "ralos", "ralva", "ralve", "ralvo", "ramal", "ramas",
        "ramea", "ramee", "rameo", "ramio", "ramon", "ramos", "rampa", "rampe", "rampo", "ranas",
        "randa", "rango", "ranos", "rapan", "rapar", "rapas", "rapaz", "rapel", "rapen", "rapes",
        "rapta", "rapte", "rapto", "raque", "raras", "rarea", "raree", "rareo", "raros", "rasan",
        "rasar", "rasas", "rasca", "rasco", "rasel", "rasen", "rases", "rasga", "rasgo", "rasos",
        "raspa", "raspe", "raspo", "rasta", "ratas", "ratea", "ratee", "rateo", "ratio", "raton",
        "ratos", "rauca", "rauco", "rauda", "raudo", "rauli", "rauta", "rayan", "rayar", "rayas",
        "rayen", "rayes", "rayon", "rayos", "razar", "razas", "razia", "razon", "reaje", "reala",
        "reama", "reame", "reamo", "reara", "reare", "rearo", "reata", "reate", "reato", "rebla",
        "reble", "reblo", "rebol", "rebus", "recae", "recai", "recel", "recen", "reces", "recia",
        "recio", "recle", "recre", "recta", "recte", "recto", "recua", "redan", "redar", "redas",
        "redel", "reden", "redes", "redil", "redol", "redor", "redox", "redro", "refez", "regar",
        "regas", "regia", "regid", "regio", "regir", "regis", "regla", "regle", "reglo", "regue",
        "rehaz", "rehen", "rehui", "rehus", "reian", "reias", "reido", "reina", "reine", "reino",
        "reira", "reire", "rejal", "rejas", "rejin", "rejon", "rejos", "rejus", "relax", "relea",
        "relee", "relei", "relej", "releo", "reles", "reloj", "relsa", "relso", "relva", "relve",
        "relvo", "reman", "remar", "remas", "remen", "remes", "remos", "renal", "renca", "renco",
        "renda", "rende", "rendi", "rendo", "renes", "renga", "rengo", "renil", "renio", "renos",
        "renta", "rente", "rento", "reñia", "reñid", "reñir", "reñis", "reoca", "reojo", "repon",
        "repta", "repte", "repto", "resal", "reses", "resma", "resol", "respe", "resta", "reste",
        "resto", "retal", "retan", "retar", "retas", "retel", "reten", "retes", "retin", "retor",
        "retos", "retro", "reuma", "reuna", "reune", "reuni", "reuno", "revea", "reven", "reveo",
        "rever", "reves", "revio", "reyan", "reyar", "reyas", "reyen", "reyes", "rezan", "rezar",
        "rezas", "rezno", "rezon", "rezos", "riada", "riais", "riata", "ribas", "ricas", "ricen",
        "rices", "ricia", "ricio", "ricos", "riega", "riego", "riela", "riele", "rielo", "riera",
        "riere", "riese", "rifan", "rifar", "rifas", "rifen", "rifes", "rifle", "rigen", "riges",
        "rigil", "rigio", "rigor", "rigua", "rilar", "rilas", "rilen", "riles", "riman", "rimar",
        "rimas", "rimel", "rimen", "rimes", "rinda", "rinde", "rindo", "ringa", "ringo", "riñan",
        "riñas", "riñen", "riñes", "riñon", "rioja", "ripan", "ripia", "ripie", "ripio", "risas",
        "risca", "risco", "risos", "rispa", "rispe", "rispo", "ritma", "ritme", "ritmo", "ritos",
        "rival", "rizal", "rizan", "rizar", "rizas", "rizon", "rizos", "roais", "roana", "roano",
        "roban", "robar", "robas", "robda", "roben", "robes", "robin", "robla", "roble", "roblo",
        "robos", "robot", "robra", "robre", "rocas", "rocea", "rocee", "rocen", "roceo", "roces",
        "rocha", "roche", "rocho", "rocin", "rocio", "rodal", "rodao", "rodar", "rodas", "rodea",
        "rodee", "rodeo", "rodia", "rodil", "rodio", "roedo", "roeis", "roera", "roere", "roete",
        "rogar", "rogas", "rogos", "rogue", "roian", "roias", "roida", "roido", "roiga", "roigo",
        "rojal", "rojas", "rojea", "rojee", "rojeo", "rojez", "rojos", "rolan", "rolar", "rolas",
        "rolda", "rolde", "roldo", "rolen", "roleo", "roles", "rolla", "rolle", "rollo", "rolos",
        "roman", "romas", "rombo", "romea", "romeo", "romin", "romis", "romos", "rompa", "rompe",
        "rompi", "rompo", "ronca", "ronce", "ronco", "ronda", "ronde", "rondo", "ronza", "ronzo",
        "roñal", "roñan", "roñar", "roñas", "roñen", "roñes", "roñia", "ropas", "ropon", "roque",
        "roran", "rorar", "roras", "roren", "rores", "rorro", "rosal", "rosan", "rosar", "rosas",
        "rosca", "rosco", "rosea", "rosee", "rosen", "roseo", "roses", "rosjo", "roson", "rosos",
        "rosta", "roste", "rosti", "rosto", "rotal", "rotan", "rotar", "rotas", "roten", "rotes",
        "rotor", "rotos", "rouge", "royal", "royan", "royas", "rozan", "rozar", "rozas", "rozna",
        "rozne", "rozno", "rozon", "rozos", "ruaba", "ruada", "ruado", "ruais", "ruana", "ruano",
        "ruara", "ruare", "ruase", "rubea", "rubeo", "rubia", "rubin", "rubio", "rubis", "rublo",
        "rubor", "rubra", "rubro", "rucan", "rucar", "rucas", "rucha", "ruche", "rucho", "rucia",
        "rucio", "rucos", "rudas", "rudos", "rueca", "rueda", "ruede", "ruedo", "ruega", "ruego",
        "rueis", "ruejo", "rueño", "rufon", "rufos", "rugan", "rugar", "rugas", "rugby", "rugen",
        "ruges", "rugia", "rugid", "rugio", "rugir", "rugis", "rugue", "ruido", "ruina", "ruine",
        "ruino", "rujan", "rujas", "rulan", "rular", "rulas", "rulen", "rules", "rulos", "rumba",
        "rumbe", "rumbo", "rumia", "rumie", "rumio", "rumor", "rumos", "runas", "runga", "rungo",
        "runos", "ruñan", "ruñar", "ruñas", "ruñen", "ruñes", "ruñia", "ruñid", "ruñir", "ruñis",
        "rupia", "rural", "rurru", "rusas", "rusco", "rusel", "rusia", "rusos", "rutan", "rutar",
        "rutas", "rutel", "ruten", "rutes", "sabea", "saben", "sabeo", "saber", "sabes", "sabia",
        "sabio", "sabir", "sable", "sabor", "sabra", "sabre", "sacan", "sacar", "sacas", "sacha",
        "sache", "sacho", "sacia", "sacie", "sacio", "sacon", "sacos", "sacra", "sacre", "sacro",
        "saeta", "saete", "saeti", "saeto", "safir", "sagas", "sagaz", "saina", "saine", "saino",
        "sajia", "sajon", "salan", "salar", "salas", "salaz", "salce", "salda", "salde", "saldo",
        "salea", "salee", "salen", "saleo", "salep", "sales", "salga", "salgo", "salia", "salid",
        "salin", "salio", "salir", "salis", "salla", "salle", "sallo", "salma", "salmo", "salol",
        "salon", "salpa", "salsa", "salso", "salta", "salte", "salto", "salud", "salva", "salve",
        "salvo", "saman", "samas", "samba", "sambo", "samia", "samio", "sampa", "sanan", "sanar",
        "sanas", "sanco", "sanea", "sanee", "sanen", "saneo", "sanes", "sango", "sanie", "sanos",
        "sansa", "sanso", "santa", "santo", "sapan", "sapas", "sapea", "sapee", "sapeo", "sapos",
        "saque", "saran", "sarao", "sarda", "sarde", "sardo", "sarga", "sargo", "saria", "sarna",
        "sarro", "sarta", "sarza", "sarzo", "sasal", "satan", "satas", "saten", "satin", "satis",
        "satos", "sauce", "sauco", "saudi", "sauna", "savia", "saxea", "saxeo", "sayal", "sayas",
        "sayon", "sayos", "sazon", "seais", "sebes", "sebos", "secan", "secar", "secas", "secon",
        "secos", "secta", "secua", "sedal", "sedan", "sedar", "sedas", "sedea", "sedee", "seden",
        "sedeo", "sedes", "segar", "segas", "segri", "segue", "segui", "segun", "segur", "seibo",
        "seico", "seise", "sella", "selle", "sello", "selva", "semas", "semen", "semis", "senda",
        "senes", "senil", "senos", "senta", "sente", "senti", "sento", "señal", "señar", "señas",
        "señor", "seora", "sepan", "sepas", "sepia", "septo", "seque", "seran", "seras", "serba",
        "serbo", "seres", "seria", "serie", "serio", "serna", "seron", "serpa", "serra", "serre",
        "serro", "servi", "servo", "sesea", "sesee", "sesen", "seseo", "sesga", "sesgo", "sesil",
        "sesma", "sesmo", "sesos", "setal", "setas", "setos", "sexan", "sexar", "sexas", "sexen",
        "sexes", "sexma", "sexmo", "sexos", "sexta", "sexto", "shock", "short", "shuar", "sibil",
        "siclo", "sidas", "sidra", "siega", "siego", "siena", "sieso", "siete", "sifon", "sifue",
        "sigan", "sigas", "sigla", "siglo", "sigma", "signa", "signe", "signo", "sigua", "sigue",
        "silba", "silbe", "silbo", "silex", "silfo", "silga", "silgo", "silla", "silva", "simas",
        "simia", "simil", "simio", "simon", "simpa", "simun", "singa", "singo", "sioux", "sique",
        "sirga", "sirgo", "siria", "sirin", "sirio", "sirle", "sirte", "sirva", "sirve", "sirvo",
        "sisal", "sisan", "sisar", "sisas", "sisca", "sisea", "sisee", "sisen", "siseo", "sises",
        "sismo", "sison", "sitas", "sitia", "sitie", "sitio", "sitos", "situa", "situe", "situo",
        "soasa", "soase", "soaso", "soban", "sobao", "sobar", "sobas", "soben", "sobeo", "sobes",
        "sobon", "sobos", "sobra", "sobre", "sobro", "socas", "socaz", "soche", "socia", "socio",
        "socol", "sodas", "sodio", "soeza", "sofas", "sogas", "sogun", "sojas", "solan", "solar",
        "solas", "solaz", "solda", "solde", "soldo", "solea", "soled", "solee", "solen", "soleo",
        "soler", "soles", "solfa", "solia", "solio", "solla", "sollo", "solos", "solta", "solte",
        "solto", "somas", "somos", "sonad", "sonar", "sonas", "sonda", "sonde", "sondo", "sonio",
        "sonsa", "sonso", "sonta", "sonto", "soñad", "soñar", "soñas", "soñes", "sopan", "sopar",
        "sopas", "sopea", "sopee", "sopen", "sopeo", "sopes", "sopie", "sopla", "sople", "soplo",
        "sopon", "sopor", "sorba", "sorbe", "sorbi", "sorbo", "sorce", "sorda", "sordo", "sorgo",
        "sorna", "sorne", "sorno", "soror", "soros", "sorra", "sosal", "sosas", "sosar", "sosia",
        "sosos", "sotar", "sotas", "sotil", "sotol", "sotos", "sovoz", "split", "sport", "spray",
        "stand", "stent", "stock", "suaba", "suabo", "suata", "suato", "suave", "suazi", "suban",
        "subas", "suben", "subeo", "subes", "subia", "subid", "subio", "subir", "subis", "subte",
        "suche", "sucia", "sucio", "sucre", "sudan", "sudar", "sudas", "suden", "sudes", "sudor",
        "sueca", "sueco", "suela", "suele", "suelo", "suena", "suene", "sueno", "sueña", "sueñe",
        "sueño", "suero", "sueste", "sufra", "sufre", "sufri", "sufro", "suido", "suite", "suiza",
        "suizo", "sulco", "sulla", "suman", "sumar", "sumas", "sumen", "sumes", "sumia", "sumid",
        "sumio", "sumir", "sumis", "sumos", "sumun", "sunca", "sunco", "sunna", "sunni", "super",
        "supia", "supla", "suple", "supli", "suplo", "supon", "sural", "suras", "surca", "surco",
        "surda", "surde", "surdi", "surdo", "surfs", "surge", "surgi", "surja", "surjo", "surta",
        "surte", "surti", "surto", "sushi", "susto", "sutas", "sutes", "sutil", "suyas", "suyos",
        "suzon", "swing", "tabal", "tabas", "tabea", "tabes", "tabla", "table", "tablo", "tabon",
        "tabor", "tabus", "tacan", "tacar", "tacas", "tacen", "taces", "tacet", "tacha", "tache",
        "tacho", "tacon", "tacos", "tacto", "tafia", "tafon", "tafos", "tafur", "tagua", "tahas",
        "tahur", "taifa", "taiga", "taima", "taime", "taimo", "taina", "taino", "taipa", "taira",
        "taire", "taita", "tajan", "tajar", "tajas", "tajea", "tajee", "tajen", "tajeo", "tajes",
        "tajin", "tajon", "tajos", "talan", "talar", "talas", "talco", "talea", "taled", "talen",
        "tales", "talgo", "talin", "talio", "talla", "talle", "tallo", "talma", "talon", "talos",
        "talpa", "talud", "tamal", "tamba", "tambo", "tamil", "tamiz", "tamos", "tanda", "tanga",
        "tange", "tangi", "tango", "tanja", "tanjo", "tanka", "tanor", "tanta", "tanto", "tanza",
        "tañan", "tañas", "tañed", "tañen", "tañer", "tañes", "tañia", "tapan", "tapar", "tapas",
        "tapea", "tapee", "tapen", "tapeo", "taper", "tapes", "tapia", "tapie", "tapin", "tapio",
        "tapir", "tapis", "tapiz", "tapon", "tapos", "taque", "tarad", "taran", "tarar", "taras",
        "taray", "tarca", "tarco", "tarda", "tarde", "tardo", "tarea", "taren", "tares", "tarin",
        "tarja", "tarje", "tarjo", "tarma", "tarot", "tarra", "tarro", "tarso", "tarta", "tasad",
        "tasan", "tasar", "tasas", "tasca", "tasco", "tasen", "tases", "tasia", "tasio", "tasto",
        "tatas", "tatay", "tatos", "tatua", "tatue", "tatuo", "tatus", "tauca", "tauco", "taula",
        "tauro", "taxis", "taxon", "tayan", "tayar", "tayas", "tayen", "tayes", "tayin", "tayul",
        "tazan", "tazar", "tazas", "tazon", "teais", "teame", "tebea", "tebeo", "tecas", "techa",
        "teche", "techo", "tecla", "tecle", "teclo", "tecol", "tedas", "tedio", "tegea", "tegeo",
        "tegua", "tegue", "tehul", "teina", "tejan", "tejar", "tejas", "tejed", "tejen", "tejer",
        "tejes", "tejia", "tejio", "tejon", "tejos", "telar", "telas", "teles", "telex", "telon",
        "teman", "temar", "temas", "temed", "temen", "temer", "temes", "temia", "temio", "temor",
        "tempo", "tenaz", "tenca", "tende", "tendi", "tened", "tener", "tenes", "tenga", "tengo",
        "tenia", "tenio", "tenis", "tenor", "tensa", "tense", "tenso", "tenta", "tente", "tento",
        "tenue", "teñia", "teñid", "teñir", "teñis", "teosa", "teoso", "tepuy", "teque", "terca",
        "terco", "terma", "termo", "terna", "terne", "terno", "tersa", "terse", "terso", "tesan",
        "tesar", "tesas", "tesen", "teses", "tesis", "tesla", "teson", "tesos", "testa", "teste",
        "testo", "tetan", "tetar", "tetas", "teten", "tetes", "teton", "tetra", "tetro", "texto",
        "tiaca", "tiara", "tibar", "tibes", "tibia", "tibie", "tibio", "tibor", "ticas", "ticos",
        "tiene", "tiesa", "tieso", "tifon", "tifos", "tifus", "tigra", "tigre", "tigua", "tigue",
        "tijas", "tijul", "tilas", "tilda", "tilde", "tildo", "tilia", "tilin", "tilla", "tille",
        "tillo", "tilma", "tilos", "timan", "timar", "timas", "timba", "timbo", "timen", "times",
        "timol", "timon", "timos", "timpa", "tinas", "tinca", "tinco", "tinea", "tineo", "tinge",
        "tinos", "tinta", "tinte", "tinto", "tiñan", "tiñas", "tiñen", "tiñes", "tipas", "tipeo",
        "tipex", "tiple", "tipoi", "tipos", "tipoy", "tique", "tiqui", "tiran", "tirar", "tiras",
        "tiren", "tires", "tiria", "tirio", "tiron", "tiros", "tirro", "tirso", "tirte", "tisis",
        "tiste", "titan", "titar", "titas", "titea", "titee", "titeo", "titil", "titis", "titos",
        "tizas", "tizna", "tizne", "tizno", "tizon", "tizos", "tlaco", "toaba", "toada", "toado",
        "toais", "toara", "toare", "toase", "tobar", "tobas", "tocan", "tocar", "tocas", "tocha",
        "toche", "tocho", "tocia", "tocio", "tocon", "tocos", "tocte", "todas", "todia", "todos",
        "toesa", "tofos", "togas", "tojal", "tojos", "tolas", "tolda", "tolde", "toldo", "tolla",
        "tollo", "tolmo", "tolon", "tolva", "toman", "tomar", "tomas", "tomen", "tomes", "tomin",
        "tomon", "tomos", "tonal", "tonan", "tonar", "tonas", "tonca", "tondo", "tonel", "tonen",
        "toner", "tones", "tonga", "tongo", "tonos", "tonta", "tonto", "toñar", "toñil", "topan",
        "topar", "topas", "topea", "topee", "topen", "topeo", "topes", "topia", "topil", "topon",
        "topos", "toque", "toqui", "toral", "toras", "torax", "torca", "torce", "torci", "torco",
        "torda", "tordo", "torea", "toree", "toreo", "tores", "torga", "torgo", "toril", "torio",
        "tormo", "torna", "torne", "torno", "toron", "toros", "torpe", "torra", "torre", "torro",
        "torso", "torta", "torva", "torvo", "tosan", "tosas", "tosca", "tosco", "tosed", "tosen",
        "toser", "toses", "tosia", "tosio", "tosta", "toste", "tosto", "total", "totem", "totis",
        "totol", "tours", "tovar", "tovas", "tozan", "tozar", "tozas", "tozos", "traba", "trabe",
        "trabo", "traca", "trace", "traed", "traen", "traer", "traes", "trafa", "traga", "trago",
        "traia", "traje", "trajo", "trama", "trame", "tramo", "trapa", "trape", "trapo", "traro",
        "trata", "trate", "trato", "travo", "traza", "trazo", "trebo", "trece", "trefe", "treja",
        "trema", "treme", "tremi", "tremo", "trena", "treno", "treos", "trepa", "trepe", "trepo",
        "treta", "triad", "trial", "trian", "triar", "trias", "tribu", "trice", "trien", "tries",
        "triga", "trigo", "trile", "trina", "trine", "trino", "trios", "tripa", "tripe", "tripi",
        "tripo", "trisa", "trise", "triso", "triza", "trizo", "troca", "troce", "troco", "troja",
        "troje", "trola", "trole", "trona", "trone", "trono", "tropa", "tropo", "trota", "trote",
        "troto", "trova", "trove", "trovo", "troza", "trozo", "truca", "truco", "trues", "trufa",
        "trufe", "trufo", "truja", "trusa", "trust", "tuani", "tubas", "tubey", "tubos", "tucan",
        "tucas", "tucia", "tucos", "tucun", "tudas", "tudel", "tueca", "tueco", "tuera", "tuero",
        "tufea", "tufee", "tufeo", "tufos", "tuina", "tular", "tules", "tulio", "tulpa", "tumba",
        "tumbe", "tumbo", "tumor", "tumos", "tunan", "tunar", "tunas", "tunca", "tunco", "tunda",
        "tunde", "tundi", "tundo", "tunea", "tunee", "tunen", "tuneo", "tunes", "tunjo", "tunos",
        "tunta", "tupas", "tupen", "tupes", "tupia", "tupid", "tupin", "tupio", "tupir", "tupis",
        "turar", "turba", "turbe", "turbo", "turca", "turco", "turma", "turna", "turne", "turno",
        "turon", "turra", "turre", "turro", "tusar", "tusas", "tusca", "tusco", "tusen", "tuses",
        "tuson", "tusos", "tutas", "tutea", "tutee", "tuteo", "tutia", "tutor", "tutos", "tutsi",
        "tuyas", "tuyos", "tuzas", "ubica", "ubico", "ubies", "ubios", "ubres", "ucase", "uebos",
        "ufana", "ufane", "ufano", "ugier", "ujier", "ujule", "ulaga", "ulala", "ulano", "ulema",
        "ultra", "ulula", "ulule", "ululo", "umbra", "umbro", "umero", "unais", "uncen", "unces",
        "uncia", "uncid", "uncio", "uncir", "uncis", "ungen", "unges", "ungia", "ungid", "ungio",
        "ungir", "ungis", "unian", "unias", "unica", "unico", "unida", "unido", "union", "unira",
        "unire", "unjan", "unjas", "untan", "untar", "untas", "unten", "untes", "untos", "unzan",
        "unzas", "uñada", "uñado", "uñate", "uñazo", "uñera", "uñere", "uñero", "uñese", "uñeta",
        "uñian", "uñias", "uñida", "uñido", "uñira", "uñire", "uñosa", "uñoso", "uñudo", "upaba",
        "upada", "upado", "upais", "upara", "upare", "upase", "upupa", "urape", "urato", "urbes",
        "urces", "urdan", "urdas", "urden", "urdes", "urdia", "urdid", "urdio", "urdir", "urdis",
        "urgen", "urges", "urgia", "urgid", "urgio", "urgir", "urgis", "urica", "urico", "urjan",
        "urjas", "urnas", "urubu", "urucu", "uruga", "usaba", "usada", "usado", "usais", "usaje",
        "usara", "usare", "usase", "usgos", "usier", "usina", "usted", "usual", "usura", "usure",
        "usuro", "utero", "uvada", "uvate", "uvula", "vacan", "vacar", "vacas", "vacia", "vacie",
        "vacio", "vacua", "vacuo", "vadea", "vadee", "vadeo", "vados", "vafea", "vafee", "vafeo",
        "vagan", "vagar", "vagas", "vagen", "vages", "vagia", "vagid", "vagio", "vagir", "vagis",
        "vagon", "vagos", "vague", "vahan", "vahar", "vahas", "vahea", "vahee", "vahen", "vaheo",
        "vahes", "vahos", "vaida", "vaina", "vajas", "vajea", "vajee", "vajeo", "valar", "valen",
        "valer", "vales", "valet", "valga", "valgo", "valia", "valio", "valla", "valle", "vallo",
        "valon", "valor", "valsa", "valse", "valso", "valua", "value", "valuo", "valva", "vamos",
        "vampa", "vanas", "vanea", "vanee", "vaneo", "vanos", "vapor", "varal", "varan", "varar",
        "varas", "varea", "varee", "varen", "vareo", "vares", "varga", "varia", "varie", "vario",
        "varis", "variz", "varon", "vasar", "vasas", "vasca", "vasco", "vasos", "vasta", "vasto",
        "vater", "vates", "vatio", "vayan", "vayas", "veais", "vecen", "veces", "vedan", "vedar",
        "vedas", "veden", "vedes", "vegas", "veian", "veias", "vejan", "vejar", "vejas", "vejen",
        "vejes", "vejez", "velan", "velar", "velas", "velay", "velen", "veles", "velis", "veliz",
        "vello", "velon", "velos", "veloz", "vemos", "venal", "venas", "vence", "venci", "venda",
        "vende", "vendi", "vendo", "venga", "vengo", "venia", "venid", "venir", "venis", "venta",
        "venus", "venza", "venzo", "veran", "veras", "veraz", "verba", "verbi", "verbo", "verde",
        "verga", "verge", "veria", "veril", "verja", "verme", "vermu", "veros", "versa", "verse",
        "verso", "verte", "verti", "vespa", "veste", "vesti", "vetan", "vetar", "vetas", "vetea",
        "vetee", "veten", "veteo", "vetes", "veton", "vetos", "vezan", "vezar", "vezas", "viada",
        "viaja", "viaje", "viajo", "viale", "vials", "viasc", "vibra", "vibre", "vibro", "vicha",
        "viche", "vicho", "vichy", "vicia", "vicie", "vicio", "vicoa", "victo", "vidal", "vidas",
        "video", "vidia", "vidon", "vidro", "vieja", "viejo", "viene", "viera", "viere", "viesa",
        "viese", "vigas", "vigia", "vigie", "vigio", "vigor", "viles", "villa", "vilos", "vimos",
        "vinal", "vinar", "vinca", "vinco", "vinda", "vinea", "vinee", "vineo", "vinos", "vinta",
        "viola", "viole", "violo", "viran", "virar", "viras", "viren", "vireo", "vires", "virgo",
        "viril", "virio", "virol", "viron", "virus", "visan", "visar", "visas", "visco", "visea",
        "visee", "visen", "viseo", "vises", "visir", "vison", "visor", "visos", "vista", "viste",
        "visto", "vital", "vitan", "vitar", "vitas", "viten", "vites", "vitre", "vitro", "viuda",
        "viudo", "vivac", "vivan", "vivar", "vivas", "vivaz", "viven", "vives", "vivez", "vivia",
        "vivid", "vivio", "vivir", "vivis", "vivos", "voace", "vocal", "vocea", "vocee", "voceo",
        "voces", "vodca", "vodka", "voila", "volar", "volas", "volca", "volco", "volea", "volee",
        "voleo", "volon", "volts", "volvi", "volvo", "vomer", "voraz", "vosea", "vosee", "voseo",
        "votan", "votar", "votas", "voten", "votes", "votri", "votos", "vudus", "vuela", "vuele",
        "vuelo", "vuesa", "vueso", "vulgo", "vulto", "vulva", "vusco", "weber", "wiener", "xinca",
        "xiote", "yacal", "yacan", "yacas", "yacen", "yacer", "yaces", "yacia", "yacio", "yacon",
        "yagan", "yagas", "yagua", "yaiti", "yamao", "yambo", "yampa", "yanas", "yanta", "yante",
        "yanto", "yapas", "yaque", "yaqui", "yarda", "yarey", "yaros", "yatag", "yatai", "yatay",
        "yates", "yayas", "yayos", "yazca", "yazco", "yazga", "yazgo", "yedgo", "yedra", "yegua",
        "yelgo", "yelmo", "yemas", "yendo", "yenes", "yente", "yeral", "yerba", "yerga", "yergo",
        "yerma", "yerme", "yermo", "yerna", "yerno", "yeros", "yerra", "yerre", "yerro", "yersi",
        "yerta", "yerto", "yervo", "yesal", "yesar", "yesca", "yesid", "yeson", "yesos", "yeyos",
        "yezgo", "yidis", "yihad", "yodar", "yodas", "yoden", "yodes", "yodos", "yogas", "yogui",
        "yogur", "yolas", "yoqui", "yucal", "yucas", "yucpa", "yugos", "yumba", "yumbo", "yunga",
        "yunta", "yunto", "yuras", "yuyal", "yuyos", "zabra", "zabro", "zacas", "zacea", "zacee",
        "zaceo", "zafan", "zafar", "zafas", "zafen", "zafes", "zafia", "zafio", "zafir", "zafon",
        "zafos", "zafra", "zafre", "zagal", "zagas", "zagua", "zahen", "zahon", "zaida", "zaina",
        "zaino", "zaire", "zajas", "zalas", "zalba", "zalbo", "zalea", "zalee", "zaleo", "zalla",
        "zalle", "zallo", "zamba", "zambo", "zampa", "zampe", "zampo", "zanca", "zanco", "zanga",
        "zanja", "zanje", "zanjo", "zapan", "zapar", "zapas", "zapea", "zapee", "zapen", "zapeo",
        "zapes", "zaque", "zarbo", "zarca", "zarco", "zares", "zarja", "zarpa", "zarpe", "zarpo",
        "zarza", "zarzo", "zasca", "zatas", "zayas", "zazas", "zazos", "zebra", "zedas", "zeina",
        "zejel", "zenda", "zendo", "zenit", "zetas", "zocas", "zoclo", "zocos", "zofra", "zoilo",
        "zoizo", "zolle", "zomas", "zombi", "zomos", "zompa", "zompo", "zonal", "zonas", "zonda",
        "zonta", "zonto", "zonza", "zonzo", "zopas", "zopes", "zopos", "zoque", "zorra", "zorro",
        "zotal", "zotes", "zotol", "zuavo", "zubia", "zudas", "zueca", "zueco", "zuela", "zuiza",
        "zulla", "zulle", "zullo", "zumba", "zumbe", "zumbo", "zumos", "zunza", "zuñan", "zuñas",
        "zuñen", "zuñes", "zuñia", "zuñid", "zuñir", "zuñis", "zupia", "zurba", "zurce", "zurci",
        "zurda", "zurdo", "zurea", "zuree", "zureo", "zurra", "zurre", "zurri", "zurro", "zurza",
        "zurzo", "zuzar", "zuzon"
    };

    std::ofstream out(targetFile);
    if (!out.is_open()) {
        return;
    }
    for (const char* w : kFallbackWords) {
        if (wordle_text::splitNormalizedLetters(w).size() == 5) {
            out << w << '\n';
        }
    }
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
        const std::string clean = trim(line);
        if (clean.empty() || clean[0] == '#') {
            continue;
        }
        const auto eq = clean.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = trim(std::string_view(clean).substr(0, eq));
        const std::string val = trim(std::string_view(clean).substr(eq + 1));
        if (key == "language" && !val.empty()) {
            cfg.language = val;
        } else if (key == "daily_limit") {
            cfg.dailyLimit = (val == "true" || val == "1" || val == "on" || val == "si");
        }
    }
    return cfg;
}

bool WordleStorage::saveConfig(const WordleConfig& config) const {
    std::error_code ec;
    fs::create_directories(baseDir_, ec);

    std::ofstream out(configPath());
    if (!out.is_open()) {
        return false;
    }
    out << "# Configuracion de Wordle (Cbita)\n";
    out << "language=" << config.language << '\n';
    out << "daily_limit=" << (config.dailyLimit ? "true" : "false") << '\n';
    return true;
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
        const std::string original = trim(line);
        if (original.empty() || original[0] == '#') {
            continue;
        }
        const auto letters = wordle_text::splitNormalizedLetters(original);
        if (letters.size() != WordleGame::kWordLength) {
            continue;
        }
        const std::string norm = joinLetters(letters);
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
        const std::string clean = trim(line);
        if (clean.empty() || clean[0] == '#') {
            continue;
        }
        // Formato: "YYYY-MM-DD PALABRA_NORM palabra_original" o solo "PALABRA"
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
    return true;
}

bool WordleStorage::clearUsedWords(const std::string& lang) const {
    std::ofstream out(usedWordsPath(lang), std::ios::trunc);
    return out.is_open();
}

WordleDailyState WordleStorage::loadDailyState() const {
    WordleDailyState state;
    std::ifstream in(dailyStatePath());
    if (!in.is_open()) {
        return state;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string clean = trim(line);
        if (clean.empty() || clean[0] == '#') {
            continue;
        }
        const auto eq = clean.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = trim(std::string_view(clean).substr(0, eq));
        const std::string val = trim(std::string_view(clean).substr(eq + 1));

        if (key == "date") state.date = val;
        else if (key == "language") state.language = val;
        else if (key == "target_norm") state.targetNorm = val;
        else if (key == "target_display") state.targetDisplay = val;
        else if (key == "status") state.status = val;
        else if (key == "guesses") state.guesses = splitComma(val);
        else if (key == "played") state.played = std::atoi(val.c_str());
        else if (key == "won") state.won = std::atoi(val.c_str());
        else if (key == "streak") state.streak = std::atoi(val.c_str());
        else if (key == "max_streak") state.maxStreak = std::atoi(val.c_str());
    }
    return state;
}

bool WordleStorage::saveDailyState(const WordleDailyState& state) const {
    std::error_code ec;
    fs::create_directories(baseDir_, ec);

    std::ofstream out(dailyStatePath());
    if (!out.is_open()) {
        return false;
    }
    out << "# Estado diario y estadisticas de Wordle\n";
    out << "date=" << state.date << '\n';
    out << "language=" << state.language << '\n';
    out << "target_norm=" << state.targetNorm << '\n';
    out << "target_display=" << state.targetDisplay << '\n';
    out << "status=" << state.status << '\n';
    out << "guesses=" << joinComma(state.guesses) << '\n';
    out << "played=" << state.played << '\n';
    out << "won=" << state.won << '\n';
    out << "streak=" << state.streak << '\n';
    out << "max_streak=" << state.maxStreak << '\n';
    return true;
}

// ============================================================================
// Evaluación de Wordle
// ============================================================================

std::array<LetterStatus, 5> evaluateWordleGuess(const std::vector<std::string>& target,
                                                const std::vector<std::string>& guess) {
    std::array<LetterStatus, 5> result{};
    result.fill(LetterStatus::Absent);

    if (target.size() != 5 || guess.size() != 5) {
        return result;
    }

    std::map<std::string, int> remaining;
    for (int i = 0; i < 5; ++i) {
        if (guess[i] == target[i]) {
            result[i] = LetterStatus::Correct;
        } else {
            remaining[target[i]] += 1;
        }
    }

    for (int i = 0; i < 5; ++i) {
        if (result[i] == LetterStatus::Correct) {
            continue;
        }
        auto it = remaining.find(guess[i]);
        if (it != remaining.end() && it->second > 0) {
            result[i] = LetterStatus::Present;
            it->second -= 1;
        }
    }

    return result;
}

// ============================================================================
// WordleGame
// ============================================================================

WordleGame::WordleGame(WordleStorage storage, std::string todayDate)
    : storage_(std::move(storage)),
      today_(todayDate.empty() ? wordle_text::currentDateIso() : std::move(todayDate)),
      rng_(static_cast<unsigned int>(
          std::chrono::steady_clock::now().time_since_epoch().count())) {}

bool WordleGame::initialize() {
    if (!storage_.ensureInitialized()) {
        statusMessage_ = "Error al crear carpeta de assets/wordle.";
        statusColor_ = cbitui::Color::BrightRed();
        return false;
    }

    availableLangs_ = storage_.availableLanguages();
    config_ = storage_.loadConfig();
    if (std::find(availableLangs_.begin(), availableLangs_.end(), config_.language) == availableLangs_.end()) {
        config_.language = availableLangs_.empty() ? "es" : availableLangs_.front();
        storage_.saveConfig(config_);
    }

    loadLanguageData(config_.language);
    if (dictionary_.empty()) {
        statusMessage_ = "No se pudo cargar el diccionario de idioma '" + config_.language + "'.";
        statusColor_ = cbitui::Color::BrightRed();
        return false;
    }

    dailyState_ = storage_.loadDailyState();
    prepareSession(false);
    return true;
}

void WordleGame::loadLanguageData(const std::string& lang) {
    dictionary_ = storage_.loadDictionary(lang);
    validWords_.clear();
    validWords_.reserve(dictionary_.size());
    for (const auto& entry : dictionary_) {
        validWords_.insert(entry.normalized);
    }
}

WordEntry WordleGame::pickUnusedWord() {
    auto used = storage_.loadUsedWords(config_.language);
    std::vector<const WordEntry*> candidates;
    candidates.reserve(dictionary_.size());

    for (const auto& entry : dictionary_) {
        if (used.find(entry.normalized) == used.end()) {
            candidates.push_back(&entry);
        }
    }

    // Si ya se han usado todas las palabras del diccionario, reiniciamos el historial
    if (candidates.empty()) {
        storage_.clearUsedWords(config_.language);
        for (const auto& entry : dictionary_) {
            candidates.push_back(&entry);
        }
    }

    std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
    const WordEntry chosen = *candidates[dist(rng_)];
    storage_.appendUsedWord(config_.language, today_, chosen);
    return chosen;
}

void WordleGame::prepareSession(bool forceNewWord) {
    currentInput_.clear();
    guessesLetters_.clear();
    guessResults_.clear();
    keyboardStatus_.clear();

    const bool sameDay = (dailyState_.date == today_);
    const bool sameLang = (dailyState_.language == config_.language);
    const bool hasValidTarget = !dailyState_.targetNorm.empty() &&
                                wordle_text::splitNormalizedLetters(dailyState_.targetNorm).size() == kWordLength;

    if (!forceNewWord && sameDay && sameLang && hasValidTarget) {
        // Reanudar la partida del día (o mostrar el resultado si ya terminó hoy)
        targetLetters_ = wordle_text::splitNormalizedLetters(dailyState_.targetNorm);
        for (const auto& g : dailyState_.guesses) {
            auto letters = wordle_text::splitNormalizedLetters(g);
            if (letters.size() == kWordLength) {
                guessResults_.push_back(evaluateWordleGuess(targetLetters_, letters));
                guessesLetters_.push_back(std::move(letters));
            }
        }
        rebuildKeyboardStatus();

        if (dailyState_.status == "won") {
            statusMessage_ = "¡Acertaste hoy (" + wordle_text::toUpperUtf8(dailyState_.targetDisplay) +
                             ")! " + (config_.dailyLimit ? "Vuelve mañana." : "[Enter] Nueva palabra.");
            statusColor_ = cbitui::Color::BrightGreen();
        } else if (dailyState_.status == "lost") {
            statusMessage_ = "Palabra de hoy: " + wordle_text::toUpperUtf8(dailyState_.targetDisplay) +
                             ". " + (config_.dailyLimit ? "Vuelve mañana." : "[Enter] Nueva palabra.");
            statusColor_ = cbitui::Color::BrightRed();
        } else {
            statusMessage_ = "Adivina la palabra de 5 letras (" + WordleStorage::languageDisplayName(config_.language) + ")";
            statusColor_ = cbitui::Color::BrightCyan();
        }
        return;
    }

    // Nueva partida: elegir palabra no usada previamente y persistirla con la fecha de hoy
    const WordEntry chosen = pickUnusedWord();
    dailyState_.date = today_;
    dailyState_.language = config_.language;
    dailyState_.targetNorm = chosen.normalized;
    dailyState_.targetDisplay = chosen.original;
    dailyState_.status = "in_progress";
    dailyState_.guesses.clear();
    storage_.saveDailyState(dailyState_);

    targetLetters_ = wordle_text::splitNormalizedLetters(dailyState_.targetNorm);
    statusMessage_ = "Adivina la palabra de 5 letras (" + WordleStorage::languageDisplayName(config_.language) + ")";
    statusColor_ = cbitui::Color::BrightCyan();
}

void WordleGame::rebuildKeyboardStatus() {
    keyboardStatus_.clear();
    for (std::size_t row = 0; row < guessesLetters_.size(); ++row) {
        for (int col = 0; col < kWordLength; ++col) {
            const std::string& letter = guessesLetters_[row][static_cast<std::size_t>(col)];
            const LetterStatus st = guessResults_[row][static_cast<std::size_t>(col)];
            const auto it = keyboardStatus_.find(letter);
            if (it == keyboardStatus_.end() || static_cast<int>(st) > static_cast<int>(it->second)) {
                keyboardStatus_[letter] = st;
            }
        }
    }
}

bool WordleGame::isFinished() const {
    return dailyState_.status == "won" || dailyState_.status == "lost";
}

bool WordleGame::isDailyLocked() const {
    return config_.dailyLimit && dailyState_.date == today_ && isFinished();
}

void WordleGame::submitCurrentGuess() {
    if (isFinished()) {
        return;
    }

    if (static_cast<int>(currentInput_.size()) < kWordLength) {
        statusMessage_ = "Faltan letras: escribe una palabra de 5 letras.";
        statusColor_ = cbitui::Color::BrightYellow();
        return;
    }

    const std::string guessNorm = joinLetters(currentInput_);
    if (validWords_.find(guessNorm) == validWords_.end()) {
        statusMessage_ = "'" + guessNorm + "' no está en el diccionario (" + config_.language + ").";
        statusColor_ = cbitui::Color::BrightRed();
        return;
    }

    const auto eval = evaluateWordleGuess(targetLetters_, currentInput_);
    guessesLetters_.push_back(currentInput_);
    guessResults_.push_back(eval);
    dailyState_.guesses.push_back(guessNorm);
    currentInput_.clear();
    rebuildKeyboardStatus();

    const bool allCorrect = std::all_of(eval.begin(), eval.end(),
                                        [](LetterStatus st) { return st == LetterStatus::Correct; });

    if (allCorrect) {
        dailyState_.status = "won";
        dailyState_.played += 1;
        dailyState_.won += 1;
        dailyState_.streak += 1;
        dailyState_.maxStreak = std::max(dailyState_.maxStreak, dailyState_.streak);
        statusMessage_ = "¡VICTORIA en " + std::to_string(guessesLetters_.size()) + "/" +
                         std::to_string(kMaxAttempts) + "! (" +
                         wordle_text::toUpperUtf8(dailyState_.targetDisplay) + ")";
        statusColor_ = cbitui::Color::BrightGreen();
    } else if (static_cast<int>(guessesLetters_.size()) >= kMaxAttempts) {
        dailyState_.status = "lost";
        dailyState_.played += 1;
        dailyState_.streak = 0;
        statusMessage_ = "Sin intentos. La palabra era: " +
                         wordle_text::toUpperUtf8(dailyState_.targetDisplay);
        statusColor_ = cbitui::Color::BrightRed();
    } else {
        const int left = kMaxAttempts - static_cast<int>(guessesLetters_.size());
        statusMessage_ = "Te quedan " + std::to_string(left) +
                         (left == 1 ? " intento." : " intentos.");
        statusColor_ = cbitui::Color::BrightCyan();
    }

    storage_.saveDailyState(dailyState_);
}

void WordleGame::handleKey(const cbitui::KeyEvent& ke) {
    // Ctrl+C sale siempre
    if (ke.key == cbitui::Key::Character && ke.ctrl && ke.character == 'c') {
        quit_ = true;
        return;
    }

    if (mode_ == ScreenMode::Config) {
        handleConfigKey(ke);
        return;
    }

    if (ke.key == cbitui::Key::Escape) {
        quit_ = true;
        return;
    }

    if (ke.key == cbitui::Key::Tab || (ke.key == cbitui::Key::Character && ke.ctrl && ke.character == 'o')) {
        availableLangs_ = storage_.availableLanguages();
        mode_ = ScreenMode::Config;
        configCursor_ = 0;
        return;
    }

    if (isFinished()) {
        if (ke.key == cbitui::Key::Enter) {
            if (isDailyLocked()) {
                statusMessage_ = "Ya jugaste hoy (" + today_ + "). Cambia modo diario en [Tab] o vuelve mañana.";
                statusColor_ = cbitui::Color::BrightYellow();
            } else {
                prepareSession(true);
            }
        }
        return;
    }

    if (ke.key == cbitui::Key::Backspace) {
        if (!currentInput_.empty()) {
            currentInput_.pop_back();
        }
        return;
    }

    if (ke.key == cbitui::Key::Enter) {
        submitCurrentGuess();
        return;
    }

    if (ke.key == cbitui::Key::Character && !ke.ctrl && !ke.alt && !ke.text.empty()) {
        if (static_cast<int>(currentInput_.size()) >= kWordLength) {
            return;
        }
        const auto letters = wordle_text::splitNormalizedLetters(ke.text);
        if (!letters.empty()) {
            currentInput_.push_back(letters.front());
        }
    }
}

void WordleGame::handleConfigKey(const cbitui::KeyEvent& ke) {
    if (ke.key == cbitui::Key::Escape || ke.key == cbitui::Key::Tab) {
        mode_ = ScreenMode::Play;
        return;
    }

    if (ke.key == cbitui::Key::ArrowUp) {
        configCursor_ = (configCursor_ + 2) % 3;
        return;
    }
    if (ke.key == cbitui::Key::ArrowDown) {
        configCursor_ = (configCursor_ + 1) % 3;
        return;
    }

    const bool activate = (ke.key == cbitui::Key::Enter) ||
                          (ke.key == cbitui::Key::Character && !ke.ctrl && !ke.alt && ke.character == ' ') ||
                          (ke.key == cbitui::Key::ArrowLeft) ||
                          (ke.key == cbitui::Key::ArrowRight);
    if (!activate) {
        return;
    }

    if (configCursor_ == 0 && !availableLangs_.empty()) {
        const auto it = std::find(availableLangs_.begin(), availableLangs_.end(), config_.language);
        std::size_t idx = (it == availableLangs_.end())
            ? 0
            : static_cast<std::size_t>(std::distance(availableLangs_.begin(), it));
        if (ke.key == cbitui::Key::ArrowLeft) {
            idx = (idx + availableLangs_.size() - 1) % availableLangs_.size();
        } else {
            idx = (idx + 1) % availableLangs_.size();
        }
        const std::string newLang = availableLangs_[idx];
        if (newLang != config_.language) {
            config_.language = newLang;
            storage_.saveConfig(config_);
            loadLanguageData(config_.language);
            prepareSession(false);
        }
    } else if (configCursor_ == 1) {
        config_.dailyLimit = !config_.dailyLimit;
        storage_.saveConfig(config_);
        if (isFinished()) {
            statusMessage_ = config_.dailyLimit
                ? "Modo diario activado: 1 partida por día (" + today_ + ")."
                : "Modo libre activado: pulsa [Enter] para jugar otra palabra.";
            statusColor_ = cbitui::Color::BrightCyan();
        }
    } else if (configCursor_ == 2) {
        mode_ = ScreenMode::Play;
    }
}

void WordleGame::draw(cbitui::Screen& screen) const {
    using namespace cbitui;

    if (screen.width() < kMinTermWidth || screen.height() < kMinTermHeight) {
        const int cy = std::max(0, screen.height() / 2 - 1);
        Drawing::drawText(screen, {0, cy, screen.width(), 1},
                          "Terminal demasiado pequeña para Wordle",
                          Style{}.withForeground(Color::BrightYellow()).withBold(), Alignment::Center);
        Drawing::drawText(screen, {0, cy + 1, screen.width(), 1},
                          "Minimo: " + std::to_string(kMinTermWidth) + "x" + std::to_string(kMinTermHeight),
                          Style{}.withForeground(Color::White()), Alignment::Center);
        return;
    }

    const int originX = (screen.width() - kMinTermWidth) / 2;
    const int originY = (screen.height() - kMinTermHeight) / 2;

    if (mode_ == ScreenMode::Config) {
        drawConfigScreen(screen, originX, originY);
    } else {
        drawPlayScreen(screen, originX, originY);
    }
}

void WordleGame::drawPlayScreen(cbitui::Screen& screen, int originX, int originY) const {
    using namespace cbitui;

    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};
    const Style borderStyle = Style{}.withForeground(Color::Cyan());
    const Style titleStyle = Style{}.withForeground(Color::BrightYellow()).withBold();

    Drawing::drawBox(screen, frame, BorderStyle::Ascii, borderStyle, "W O R D L E", titleStyle);

    // Cabecera con idioma, fecha y racha
    const std::string langTag = "[" + wordle_text::toUpperUtf8(config_.language) + "]";
    const std::string modeTag = config_.dailyLimit ? "DIARIO" : "LIBRE";
    const std::string header = " Idioma: " + langTag + "  |  " + today_ +
                               "  |  " + modeTag + "  |  Racha: " + std::to_string(dailyState_.streak);
    Drawing::drawText(screen, {originX + 1, originY + 1, kMinTermWidth - 2, 1}, header,
                      Style{}.withForeground(Color::BrightWhite()).withBold(), Alignment::Center);

    // Separador superior ASCII
    screen.putChar(originX, originY + 2, '+', borderStyle);
    Drawing::drawHorizontalLine(screen, originX + 1, originY + 2, kMinTermWidth - 2, "-", borderStyle);
    screen.putChar(originX + kMinTermWidth - 1, originY + 2, '+', borderStyle);

    // Tablero ASCII 6x5 centrado (ancho = 21 cols: +---+---+---+---+---+)
    const int boardX = originX + (kMinTermWidth - 21) / 2;
    drawBoard(screen, boardX, originY + 3);

    // Mensaje de estado
    Drawing::drawText(screen, {originX + 2, originY + 16, kMinTermWidth - 4, 1},
                      statusMessage_, Style{}.withForeground(statusColor_).withBold(), Alignment::Center);

    // Teclado QWERTY + Ñ en ASCII coloreado
    drawKeyboard(screen, originX + 1, originY + 17);

    // Separador inferior ASCII
    screen.putChar(originX, originY + 20, '+', borderStyle);
    Drawing::drawHorizontalLine(screen, originX + 1, originY + 20, kMinTermWidth - 2, "-", borderStyle);
    screen.putChar(originX + kMinTermWidth - 1, originY + 20, '+', borderStyle);

    // Barra de controles
    const std::string footer = isFinished() && !isDailyLocked()
        ? "[Enter] Nueva palabra   [Tab] Config   [Esc] Salir"
        : "[A-Z/Ñ] Letra  [Bksp] Borrar  [Enter] Probar  [Tab] Config  [Esc] Salir";
    Drawing::drawText(screen, {originX + 1, originY + 21, kMinTermWidth - 2, 1},
                      footer, Style{}.withForeground(Color::BrightBlack()), Alignment::Center);
}

void WordleGame::drawBoard(cbitui::Screen& screen, int startX, int startY) const {
    using namespace cbitui;

    const Style gridStyle = Style{}.withForeground(Color::BrightBlack());
    const Style activeGridStyle = Style{}.withForeground(Color::BrightCyan());
    const std::string hLine = "+---+---+---+---+---+";

    const int activeRow = isFinished() ? -1 : static_cast<int>(guessesLetters_.size());

    for (int row = 0; row < kMaxAttempts; ++row) {
        const int yLine = startY + row * 2;
        const int yCell = yLine + 1;
        const bool isCurrent = (row == activeRow);

        screen.putText(startX, yLine, hLine, isCurrent ? activeGridStyle : gridStyle);

        for (int col = 0; col < kWordLength; ++col) {
            const int cx = startX + col * 4;
            screen.putChar(cx, yCell, '|', isCurrent ? activeGridStyle : gridStyle);

            std::string letter = " ";
            Style cellStyle = Style{}.withForeground(Color::White());

            if (row < static_cast<int>(guessesLetters_.size())) {
                letter = guessesLetters_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
                const LetterStatus st = guessResults_[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
                if (st == LetterStatus::Correct) {
                    cellStyle = Style{}.withForeground(Color::Black()).withBackground(Color::BrightGreen()).withBold();
                } else if (st == LetterStatus::Present) {
                    cellStyle = Style{}.withForeground(Color::Black()).withBackground(Color::BrightYellow()).withBold();
                } else {
                    cellStyle = Style{}.withForeground(Color::White()).withBackground(Color::BrightBlack()).withBold();
                }
            } else if (isCurrent) {
                if (col < static_cast<int>(currentInput_.size())) {
                    letter = currentInput_[static_cast<std::size_t>(col)];
                    cellStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
                } else if (col == static_cast<int>(currentInput_.size())) {
                    letter = "_";
                    cellStyle = Style{}.withForeground(Color::BrightCyan()).withBold();
                }
            }

            screen.putText(cx + 1, yCell, " " + letter + " ", cellStyle, 3);
        }
        screen.putChar(startX + kWordLength * 4, yCell, '|', isCurrent ? activeGridStyle : gridStyle);
    }

    screen.putText(startX, startY + kMaxAttempts * 2, hLine, gridStyle);
}

void WordleGame::drawKeyboard(cbitui::Screen& screen, int areaX, int startY) const {
    using namespace cbitui;

    static const std::vector<std::vector<std::string>> kRows = {
        {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
        {"A", "S", "D", "F", "G", "H", "J", "K", "L", "Ñ"},
        {"Z", "X", "C", "V", "B", "N", "M"}
    };

    const int areaWidth = kMinTermWidth - 2;
    for (std::size_t r = 0; r < kRows.size(); ++r) {
        const auto& rowKeys = kRows[r];
        const int rowWidth = static_cast<int>(rowKeys.size()) * 3;
        int curX = areaX + (areaWidth - rowWidth) / 2;

        for (const auto& keyLetter : rowKeys) {
            LetterStatus st = LetterStatus::Unknown;
            const auto it = keyboardStatus_.find(keyLetter);
            if (it != keyboardStatus_.end()) {
                st = it->second;
            }

            Style style = Style{}.withForeground(Color::White());
            if (st == LetterStatus::Correct) {
                style = Style{}.withForeground(Color::Black()).withBackground(Color::BrightGreen()).withBold();
            } else if (st == LetterStatus::Present) {
                style = Style{}.withForeground(Color::Black()).withBackground(Color::BrightYellow()).withBold();
            } else if (st == LetterStatus::Absent) {
                style = Style{}.withForeground(Color::BrightBlack()).withDim();
            }

            screen.putText(curX, startY + static_cast<int>(r), "[" + keyLetter + "]", style, 3);
            curX += 3;
        }
    }
}

void WordleGame::drawConfigScreen(cbitui::Screen& screen, int originX, int originY) const {
    using namespace cbitui;

    const Rect frame{originX, originY, kMinTermWidth, kMinTermHeight};
    const Style borderStyle = Style{}.withForeground(Color::BrightYellow());
    const Style titleStyle = Style{}.withForeground(Color::BrightWhite()).withBold();
    Drawing::drawBox(screen, frame, BorderStyle::Ascii, borderStyle, "WORDLE - CONFIGURACION", titleStyle);

    const Style normal = Style{}.withForeground(Color::White());
    const Style selected = Style{}.withForeground(Color::Black()).withBackground(Color::BrightCyan()).withBold();
    const Style dim = Style{}.withForeground(Color::BrightBlack());

    const int x = originX + 4;
    const int w = kMinTermWidth - 8;

    Drawing::drawText(screen, {x, originY + 2, w, 1},
                      "Usa [Up/Down] para elegir y [Enter / Left / Right] para cambiar:",
                      Style{}.withForeground(Color::BrightCyan()));

    const std::string opt0 = (configCursor_ == 0 ? "> " : "  ") +
                             std::string("Idioma activo      : < ") +
                             WordleStorage::languageDisplayName(config_.language) + " >";
    const std::string opt1 = (configCursor_ == 1 ? "> " : "  ") +
                             std::string("Limite 1 por dia   : < ") +
                             (config_.dailyLimit ? "ACTIVADO (ON)" : "DESACTIVADO (OFF)") + " >";
    const std::string opt2 = (configCursor_ == 2 ? "> " : "  ") +
                             std::string("[ Volver al juego ]");

    Drawing::drawText(screen, {x, originY + 5, w, 1}, opt0, configCursor_ == 0 ? selected : normal);
    Drawing::drawText(screen, {x, originY + 7, w, 1}, opt1, configCursor_ == 1 ? selected : normal);
    Drawing::drawText(screen, {x, originY + 9, w, 1}, opt2, configCursor_ == 2 ? selected : normal);

    // Mostrar idiomas detectados y estadísticas
    std::string langsList;
    for (std::size_t i = 0; i < availableLangs_.size(); ++i) {
        if (i > 0) langsList += ", ";
        langsList += availableLangs_[i];
    }
    const auto usedCount = storage_.loadUsedWords(config_.language).size();

    Drawing::drawHorizontalLine(screen, originX + 2, originY + 12, kMinTermWidth - 4, "-", dim);
    Drawing::drawText(screen, {x, originY + 13, w, 1},
                      "Idiomas detectados : " + (langsList.empty() ? "(ninguno)" : langsList), normal);
    Drawing::drawText(screen, {x, originY + 14, w, 1},
                      "Diccionario activo : " + std::to_string(dictionary_.size()) +
                          " palabras (" + std::to_string(usedCount) + " usadas)", normal);

    const int winPct = (dailyState_.played > 0)
        ? (dailyState_.won * 100 / dailyState_.played)
        : 0;
    Drawing::drawText(screen, {x, originY + 16, w, 1},
                      "Estadisticas       : " + std::to_string(dailyState_.played) + " jugadas | " +
                          std::to_string(winPct) + "% victorias | Racha max: " +
                          std::to_string(dailyState_.maxStreak),
                      Style{}.withForeground(Color::BrightGreen()));

    Drawing::drawText(screen, {x, originY + 18, w, 1},
                      "Carpeta assets     : " + storage_.baseDir().string(), dim);
    Drawing::drawText(screen, {originX + 1, originY + 21, kMinTermWidth - 2, 1},
                      "Para añadir idiomas coloca <codigo>.txt en assets/wordle/lang/   [Esc] Volver",
                      dim, Alignment::Center);
}

// ============================================================================
// CLI y bucle interactivo
// ============================================================================

namespace {

void printWordleHelp() {
    std::cout << "Uso: game wordle [subcomando]\n\n"
              << "Subcomandos:\n"
              << "  (sin argumentos)           Inicia el juego interactivo Wordle\n"
              << "  config                     Muestra la configuracion actual y los idiomas\n"
              << "  config lang <codigo>       Cambia el idioma (p. ej. 'es')\n"
              << "  config daily <on|off>      Activa o desactiva el limite de 1 partida por dia\n"
              << "  stats                      Muestra las estadisticas y palabras usadas\n"
              << "  help                       Muestra esta ayuda\n";
}

int handleConfigCli(const std::vector<std::string_view>& args) {
    WordleStorage storage;
    storage.ensureInitialized();
    WordleConfig cfg = storage.loadConfig();
    const auto langs = storage.availableLanguages();

    if (args.size() == 1) {
        std::cout << "Configuracion de Wordle:\n"
                  << "  Idioma activo : " << WordleStorage::languageDisplayName(cfg.language) << '\n'
                  << "  Limite diario : " << (cfg.dailyLimit ? "ON (1 partida por dia)" : "OFF (modo libre)") << '\n'
                  << "  Carpeta datos : " << storage.baseDir().string() << '\n'
                  << "  Idiomas       : ";
        for (std::size_t i = 0; i < langs.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << langs[i];
        }
        std::cout << '\n';
        return 0;
    }

    const std::string_view option = args[1];
    if (option == "lang" && args.size() >= 3) {
        const std::string code(args[2]);
        if (std::find(langs.begin(), langs.end(), code) == langs.end()) {
            std::cerr << "Idioma no disponible: '" << code
                      << "'. Coloca '" << code << ".txt' en " << storage.langDir().string() << '\n';
            return 1;
        }
        cfg.language = code;
        storage.saveConfig(cfg);
        std::cout << "Idioma cambiado a: " << WordleStorage::languageDisplayName(code) << '\n';
        return 0;
    }

    if (option == "daily" && args.size() >= 3) {
        const std::string_view val = args[2];
        if (val == "on" || val == "true" || val == "1") {
            cfg.dailyLimit = true;
        } else if (val == "off" || val == "false" || val == "0") {
            cfg.dailyLimit = false;
        } else {
            std::cerr << "Valor invalido para 'daily': usa 'on' o 'off'.\n";
            return 1;
        }
        storage.saveConfig(cfg);
        std::cout << "Limite diario: " << (cfg.dailyLimit ? "ON" : "OFF") << '\n';
        return 0;
    }

    printWordleHelp();
    return 1;
}

int handleStatsCli() {
    WordleStorage storage;
    storage.ensureInitialized();
    const WordleConfig cfg = storage.loadConfig();
    const WordleDailyState st = storage.loadDailyState();
    const auto used = storage.loadUsedWords(cfg.language);
    const std::string today = wordle_text::currentDateIso();
    const int winPct = (st.played > 0) ? (st.won * 100 / st.played) : 0;

    std::cout << "=== ESTADISTICAS WORDLE (" << wordle_text::toUpperUtf8(cfg.language) << ") ===\n"
              << "  Partidas jugadas : " << st.played << '\n'
              << "  Victorias        : " << st.won << " (" << winPct << "%)\n"
              << "  Racha actual     : " << st.streak << '\n'
              << "  Mejor racha      : " << st.maxStreak << '\n'
              << "  Palabras usadas  : " << used.size() << '\n'
              << "  Partida de hoy (" << today << "): "
              << (st.date == today ? st.status : "pendiente") << '\n';
    return 0;
}

} // namespace

int runWordle(const std::vector<std::string_view>& args) {
    if (!args.empty()) {
        if (args[0] == "help" || args[0] == "-h" || args[0] == "--help") {
            printWordleHelp();
            return 0;
        }
        if (args[0] == "config") {
            return handleConfigCli(args);
        }
        if (args[0] == "stats") {
            return handleStatsCli();
        }
        std::cerr << "Subcomando desconocido para wordle: '" << args[0] << "'.\n";
        printWordleHelp();
        return 1;
    }

    WordleGame game;
    if (!game.initialize()) {
        std::cerr << "Error inicializando Wordle: " << game.statusMessage() << '\n';
        return 1;
    }

    cbitui::TerminalSession session(true);
    if (!session.isActive()) {
        std::cerr << "Error al iniciar la terminal: " << session.getError() << '\n';
        return 1;
    }

    cbitui::Input input;
    cbitui::Size termSize = cbitui::Terminal::getSize();
    cbitui::Screen screen(termSize.width, termSize.height);
    cbitui::Renderer renderer;

    screen.clear();
    game.draw(screen);
    renderer.render(screen);

    while (!game.shouldQuit()) {
        cbitui::KeyEvent ke;
        bool redraw = false;
        if (input.pollKey(ke, 80)) {
            game.handleKey(ke);
            redraw = true;
        }

        const cbitui::Size currentSize = cbitui::Terminal::getSize();
        if (currentSize != screen.size()) {
            screen.resize(currentSize.width, currentSize.height);
            renderer.invalidate();
            redraw = true;
        }

        if (redraw && !game.shouldQuit()) {
            screen.clear();
            game.draw(screen);
            renderer.render(screen);
        }
    }

    return 0;
}

} // namespace cbita::games
