#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef enum {
    DOMINIO_NINGUNO = 0,
    DOMINIO_AGUA,
    DOMINIO_FUEGO,
    DOMINIO_AIRE,
    DOMINIO_TIERRA,
    DOMINIO_LUZ,
    DOMINIO_SOMBRA,
    DOMINIO_CUERPO,
    DOMINIO_EMOCION,
    DOMINIO_MOVIMIENTO,
    DOMINIO_TIEMPO,
    DOMINIO_SONIDO,
    DOMINIO_FORMA,
    DOMINIO_VIDA,
    DOMINIO_MUERTE
} dominio_poetico;

typedef enum {
    CLASE_NINGUNA = 0,
    CLASE_SUSTANTIVO,
    CLASE_VERBO,
    CLASE_ADJETIVO,
    CLASE_ADVERBIO,
    CLASE_OTRO
} clase_palabra;

typedef enum {
    NUMERO_INDEFINIDO = 0,
    NUMERO_SINGULAR,
    NUMERO_PLURAL
} numero_palabra;

typedef struct {
    dominio_poetico dominio;
    clase_palabra clase;
    numero_palabra numero;
    int intensidad;
} rasgos_poeticos;

typedef struct {
    const char *patron;
    dominio_poetico dominio;
    int intensidad;
} regla_dominio;

typedef struct {
    const char *sufijo;
    clase_palabra clase;
    int delta_intensidad;
} regla_sufijo;

static const regla_dominio palabras_clave[] = {
    {"agua", DOMINIO_AGUA, 2},
    {"mar", DOMINIO_AGUA, 3},
    {"ola", DOMINIO_AGUA, 2},
    {"olas", DOMINIO_AGUA, 2},
    {"marea", DOMINIO_AGUA, 2},
    {"rio", DOMINIO_AGUA, 2},
    {"río", DOMINIO_AGUA, 2},
    {"lluvia", DOMINIO_AGUA, 2},
    {"llanto", DOMINIO_AGUA, 2},
    {"lagrima", DOMINIO_AGUA, 2},
    {"lágrima", DOMINIO_AGUA, 2},
    {"lagrimas", DOMINIO_AGUA, 2},
    {"lágrimas", DOMINIO_AGUA, 2},
    {"espuma", DOMINIO_AGUA, 1},
    {"niebla", DOMINIO_AGUA, 1},
    {"rocio", DOMINIO_AGUA, 1},
    {"rocío", DOMINIO_AGUA, 1},
    {"fuente", DOMINIO_AGUA, 2},
    {"fuego", DOMINIO_FUEGO, 3},
    {"llama", DOMINIO_FUEGO, 3},
    {"llamas", DOMINIO_FUEGO, 3},
    {"brasa", DOMINIO_FUEGO, 2},
    {"ceniza", DOMINIO_FUEGO, 1},
    {"incendio", DOMINIO_FUEGO, 3},
    {"chispa", DOMINIO_FUEGO, 1},
    {"sol", DOMINIO_FUEGO, 3},
    {"ardor", DOMINIO_FUEGO, 2},
    {"humo", DOMINIO_FUEGO, 1},
    {"aire", DOMINIO_AIRE, 2},
    {"viento", DOMINIO_AIRE, 2},
    {"brisa", DOMINIO_AIRE, 1},
    {"soplo", DOMINIO_AIRE, 1},
    {"aliento", DOMINIO_AIRE, 2},
    {"cielo", DOMINIO_AIRE, 2},
    {"nube", DOMINIO_AIRE, 1},
    {"nubes", DOMINIO_AIRE, 1},
    {"huracan", DOMINIO_AIRE, 3},
    {"huracán", DOMINIO_AIRE, 3},
    {"tormenta", DOMINIO_AIRE, 3},
    {"tierra", DOMINIO_TIERRA, 2},
    {"piedra", DOMINIO_TIERRA, 2},
    {"polvo", DOMINIO_TIERRA, 1},
    {"barro", DOMINIO_TIERRA, 1},
    {"montana", DOMINIO_TIERRA, 3},
    {"montaña", DOMINIO_TIERRA, 3},
    {"cerro", DOMINIO_TIERRA, 2},
    {"arena", DOMINIO_TIERRA, 1},
    {"raiz", DOMINIO_TIERRA, 2},
    {"raíz", DOMINIO_TIERRA, 2},
    {"bosque", DOMINIO_TIERRA, 2},
    {"selva", DOMINIO_TIERRA, 2},
    {"jardin", DOMINIO_TIERRA, 1},
    {"jardín", DOMINIO_TIERRA, 1},
    {"flor", DOMINIO_TIERRA, 1},
    {"flores", DOMINIO_TIERRA, 1},
    {"luz", DOMINIO_LUZ, 3},
    {"claridad", DOMINIO_LUZ, 2},
    {"destello", DOMINIO_LUZ, 2},
    {"brillo", DOMINIO_LUZ, 2},
    {"aurora", DOMINIO_LUZ, 2},
    {"relampago", DOMINIO_LUZ, 3},
    {"relámpago", DOMINIO_LUZ, 3},
    {"rayo", DOMINIO_LUZ, 3},
    {"estrella", DOMINIO_LUZ, 2},
    {"sombra", DOMINIO_SOMBRA, 2},
    {"sombras", DOMINIO_SOMBRA, 2},
    {"oscuridad", DOMINIO_SOMBRA, 3},
    {"noche", DOMINIO_SOMBRA, 2},
    {"tinieblas", DOMINIO_SOMBRA, 3},
    {"penumbra", DOMINIO_SOMBRA, 1},
    {"ocaso", DOMINIO_SOMBRA, 2},
    {"abismo", DOMINIO_SOMBRA, 3},
    {"cuerpo", DOMINIO_CUERPO, 2},
    {"mano", DOMINIO_CUERPO, 1},
    {"manos", DOMINIO_CUERPO, 1},
    {"ojo", DOMINIO_CUERPO, 1},
    {"ojos", DOMINIO_CUERPO, 1},
    {"boca", DOMINIO_CUERPO, 1},
    {"piel", DOMINIO_CUERPO, 1},
    {"pecho", DOMINIO_CUERPO, 2},
    {"corazon", DOMINIO_CUERPO, 3},
    {"corazón", DOMINIO_CUERPO, 3},
    {"hueso", DOMINIO_CUERPO, 1},
    {"sangre", DOMINIO_CUERPO, 2},
    {"voz", DOMINIO_CUERPO, 2},
    {"amor", DOMINIO_EMOCION, 3},
    {"miedo", DOMINIO_EMOCION, 2},
    {"ira", DOMINIO_EMOCION, 3},
    {"alegria", DOMINIO_EMOCION, 2},
    {"alegría", DOMINIO_EMOCION, 2},
    {"tristeza", DOMINIO_EMOCION, 2},
    {"dolor", DOMINIO_EMOCION, 3},
    {"esperanza", DOMINIO_EMOCION, 2},
    {"rabia", DOMINIO_EMOCION, 3},
    {"deseo", DOMINIO_EMOCION, 2},
    {"odio", DOMINIO_EMOCION, 3},
    {"calma", DOMINIO_EMOCION, 1},
    {"pasion", DOMINIO_EMOCION, 3},
    {"pasión", DOMINIO_EMOCION, 3},
    {"nostalgia", DOMINIO_EMOCION, 2},
    {"vuelo", DOMINIO_MOVIMIENTO, 2},
    {"caida", DOMINIO_MOVIMIENTO, 2},
    {"caída", DOMINIO_MOVIMIENTO, 2},
    {"paso", DOMINIO_MOVIMIENTO, 1},
    {"camino", DOMINIO_MOVIMIENTO, 2},
    {"carrera", DOMINIO_MOVIMIENTO, 2},
    {"giro", DOMINIO_MOVIMIENTO, 1},
    {"salto", DOMINIO_MOVIMIENTO, 2},
    {"danza", DOMINIO_MOVIMIENTO, 2},
    {"viaje", DOMINIO_MOVIMIENTO, 2},
    {"tiempo", DOMINIO_TIEMPO, 2},
    {"ahora", DOMINIO_TIEMPO, 2},
    {"ayer", DOMINIO_TIEMPO, 2},
    {"manana", DOMINIO_TIEMPO, 2},
    {"mañana", DOMINIO_TIEMPO, 2},
    {"siempre", DOMINIO_TIEMPO, 3},
    {"nunca", DOMINIO_TIEMPO, 3},
    {"instante", DOMINIO_TIEMPO, 1},
    {"siglo", DOMINIO_TIEMPO, 3},
    {"alba", DOMINIO_TIEMPO, 2},
    {"sonido", DOMINIO_SONIDO, 2},
    {"silencio", DOMINIO_SONIDO, 2},
    {"grito", DOMINIO_SONIDO, 3},
    {"canto", DOMINIO_SONIDO, 2},
    {"eco", DOMINIO_SONIDO, 1},
    {"ruido", DOMINIO_SONIDO, 2},
    {"musica", DOMINIO_SONIDO, 2},
    {"música", DOMINIO_SONIDO, 2},
    {"trueno", DOMINIO_SONIDO, 3},
    {"forma", DOMINIO_FORMA, 1},
    {"circulo", DOMINIO_FORMA, 1},
    {"círculo", DOMINIO_FORMA, 1},
    {"linea", DOMINIO_FORMA, 1},
    {"línea", DOMINIO_FORMA, 1},
    {"vacio", DOMINIO_FORMA, 2},
    {"vacío", DOMINIO_FORMA, 2},
    {"centro", DOMINIO_FORMA, 1},
    {"borde", DOMINIO_FORMA, 1},
    {"hueco", DOMINIO_FORMA, 1},
    {"vida", DOMINIO_VIDA, 3},
    {"nacimiento", DOMINIO_VIDA, 3},
    {"semilla", DOMINIO_VIDA, 2},
    {"fruto", DOMINIO_VIDA, 2},
    {"respiro", DOMINIO_VIDA, 2},
    {"nino", DOMINIO_VIDA, 2},
    {"niño", DOMINIO_VIDA, 2},
    {"madre", DOMINIO_VIDA, 3},
    {"muerte", DOMINIO_MUERTE, 3},
    {"fin", DOMINIO_MUERTE, 2},
    {"tumba", DOMINIO_MUERTE, 2},
    {"cadaver", DOMINIO_MUERTE, 3},
    {"cadáver", DOMINIO_MUERTE, 3},
    {"ruina", DOMINIO_MUERTE, 2},
    {"olvido", DOMINIO_MUERTE, 2}
};

static const regla_dominio raices[] = {
    {"acu", DOMINIO_AGUA, 2},
    {"hidr", DOMINIO_AGUA, 2},
    {"mar", DOMINIO_AGUA, 2},
    {"ond", DOMINIO_AGUA, 1},
    {"fluv", DOMINIO_AGUA, 2},
    {"pluv", DOMINIO_AGUA, 2},
    {"naufrag", DOMINIO_AGUA, 2},
    {"torrente", DOMINIO_AGUA, 2},
    {"ign", DOMINIO_FUEGO, 3},
    {"pir", DOMINIO_FUEGO, 3},
    {"ard", DOMINIO_FUEGO, 2},
    {"ardi", DOMINIO_FUEGO, 2},
    {"quem", DOMINIO_FUEGO, 2},
    {"cand", DOMINIO_FUEGO, 2},
    {"combust", DOMINIO_FUEGO, 2},
    {"incendi", DOMINIO_FUEGO, 3},
    {"aer", DOMINIO_AIRE, 2},
    {"neum", DOMINIO_AIRE, 2},
    {"vent", DOMINIO_AIRE, 2},
    {"sopl", DOMINIO_AIRE, 1},
    {"brum", DOMINIO_AIRE, 1},
    {"terr", DOMINIO_TIERRA, 2},
    {"geo", DOMINIO_TIERRA, 2},
    {"petr", DOMINIO_TIERRA, 2},
    {"mont", DOMINIO_TIERRA, 2},
    {"silv", DOMINIO_TIERRA, 2},
    {"flor", DOMINIO_TIERRA, 1},
    {"herb", DOMINIO_TIERRA, 1},
    {"lod", DOMINIO_TIERRA, 1},
    {"roca", DOMINIO_TIERRA, 2},
    {"aren", DOMINIO_TIERRA, 1},
    {"lum", DOMINIO_LUZ, 2},
    {"luc", DOMINIO_LUZ, 2},
    {"clar", DOMINIO_LUZ, 2},
    {"fot", DOMINIO_LUZ, 2},
    {"brill", DOMINIO_LUZ, 2},
    {"respland", DOMINIO_LUZ, 3},
    {"destell", DOMINIO_LUZ, 2},
    {"sombr", DOMINIO_SOMBRA, 2},
    {"oscur", DOMINIO_SOMBRA, 3},
    {"noct", DOMINIO_SOMBRA, 2},
    {"umbr", DOMINIO_SOMBRA, 1},
    {"tenebr", DOMINIO_SOMBRA, 3},
    {"tiniebl", DOMINIO_SOMBRA, 3},
    {"corpor", DOMINIO_CUERPO, 2},
    {"carn", DOMINIO_CUERPO, 2},
    {"ocul", DOMINIO_CUERPO, 1},
    {"cardi", DOMINIO_CUERPO, 3},
    {"corazon", DOMINIO_CUERPO, 3},
    {"sangr", DOMINIO_CUERPO, 2},
    {"piel", DOMINIO_CUERPO, 1},
    {"am", DOMINIO_EMOCION, 2},
    {"odi", DOMINIO_EMOCION, 3},
    {"dol", DOMINIO_EMOCION, 2},
    {"goz", DOMINIO_EMOCION, 2},
    {"trist", DOMINIO_EMOCION, 2},
    {"feliz", DOMINIO_EMOCION, 2},
    {"tem", DOMINIO_EMOCION, 2},
    {"rabia", DOMINIO_EMOCION, 3},
    {"ansie", DOMINIO_EMOCION, 2},
    {"melanc", DOMINIO_EMOCION, 2},
    {"mov", DOMINIO_MOVIMIENTO, 2},
    {"camin", DOMINIO_MOVIMIENTO, 1},
    {"corr", DOMINIO_MOVIMIENTO, 2},
    {"vol", DOMINIO_MOVIMIENTO, 2},
    {"gir", DOMINIO_MOVIMIENTO, 1},
    {"danz", DOMINIO_MOVIMIENTO, 2},
    {"salt", DOMINIO_MOVIMIENTO, 2},
    {"huid", DOMINIO_MOVIMIENTO, 2},
    {"lleg", DOMINIO_MOVIMIENTO, 1},
    {"tempor", DOMINIO_TIEMPO, 2},
    {"cron", DOMINIO_TIEMPO, 2},
    {"antigu", DOMINIO_TIEMPO, 2},
    {"etern", DOMINIO_TIEMPO, 3},
    {"son", DOMINIO_SONIDO, 2},
    {"aud", DOMINIO_SONIDO, 2},
    {"cant", DOMINIO_SONIDO, 2},
    {"grit", DOMINIO_SONIDO, 3},
    {"silenc", DOMINIO_SONIDO, 2},
    {"ruid", DOMINIO_SONIDO, 2},
    {"music", DOMINIO_SONIDO, 2},
    {"form", DOMINIO_FORMA, 1},
    {"figur", DOMINIO_FORMA, 1},
    {"circ", DOMINIO_FORMA, 1},
    {"rect", DOMINIO_FORMA, 1},
    {"viv", DOMINIO_VIDA, 3},
    {"nac", DOMINIO_VIDA, 3},
    {"crec", DOMINIO_VIDA, 2},
    {"bio", DOMINIO_VIDA, 2},
    {"fertil", DOMINIO_VIDA, 2},
    {"germ", DOMINIO_VIDA, 2},
    {"brot", DOMINIO_VIDA, 2},
    {"muert", DOMINIO_MUERTE, 3},
    {"mor", DOMINIO_MUERTE, 3},
    {"funeb", DOMINIO_MUERTE, 2},
    {"cadav", DOMINIO_MUERTE, 3},
    {"aniquil", DOMINIO_MUERTE, 3},
    {"tumb", DOMINIO_MUERTE, 2},
    {"sepult", DOMINIO_MUERTE, 2}
};

static int es_espacio(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static void copiar_minuscula(const char *origen, char *destino, size_t capacidad) {
    size_t i = 0;
    size_t j = 0;
    if (!destino || capacidad == 0) return;
    if (!origen) {
        destino[0] = 0;
        return;
    }
    while (origen[i] && j + 1 < capacidad) {
        unsigned char c = (unsigned char)origen[i];
        if (c >= 'A' && c <= 'Z') {
            destino[j++] = (char)(c - 'A' + 'a');
            i++;
        } else if (c == 0xC3 && (unsigned char)origen[i + 1] != 0) {
            unsigned char d = (unsigned char)origen[i + 1];
            if (d >= 0x81 && d <= 0x9A && d != 0x97) {
                destino[j++] = (char)0xC3;
                if (j + 1 < capacidad) destino[j++] = (char)(d + 0x20);
                i += 2;
            } else {
                destino[j++] = (char)c;
                if (j + 1 < capacidad) destino[j++] = (char)d;
                i += 2;
            }
        } else {
            destino[j++] = (char)c;
            i++;
        }
    }
    destino[j] = 0;
}

static int texto_igual(const char *a, const char *b) {
    if (!a || !b) return 0;
    return strcmp(a, b) == 0;
}

static int empieza_con(const char *texto, const char *prefijo) {
    size_t lt;
    size_t lp;
    if (!texto || !prefijo) return 0;
    lt = strlen(texto);
    lp = strlen(prefijo);
    if (lp > lt) return 0;
    return memcmp(texto, prefijo, lp) == 0;
}

static int termina_con(const char *texto, const char *sufijo) {
    size_t lt;
    size_t ls;
    if (!texto || !sufijo) return 0;
    lt = strlen(texto);
    ls = strlen(sufijo);
    if (ls > lt) return 0;
    return memcmp(texto + (lt - ls), sufijo, ls) == 0;
}


static numero_palabra detectar_numero(const char *palabra) {
    size_t l;
    if (!palabra) return NUMERO_INDEFINIDO;
    l = strlen(palabra);
    if (l < 2) return NUMERO_INDEFINIDO;
    if (palabra[l - 1] != 's') return NUMERO_SINGULAR;
    if (l >= 2 && palabra[l - 2] == 's') return NUMERO_SINGULAR;
    if (l < 3) return NUMERO_INDEFINIDO;
    return NUMERO_PLURAL;
}

static int detectar_intensidad_sufijo(const char *palabra) {
    if (!palabra) return 0;
    if (termina_con(palabra, "ísimo") || termina_con(palabra, "isimo")) return 2;
    if (termina_con(palabra, "ísima") || termina_con(palabra, "isima")) return 2;
    if (termina_con(palabra, "ísimos") || termina_con(palabra, "isimos")) return 2;
    if (termina_con(palabra, "ísimas") || termina_con(palabra, "isimas")) return 2;
    if (termina_con(palabra, "azo")) return 2;
    if (termina_con(palabra, "aza")) return 2;
    if (termina_con(palabra, "azos")) return 2;
    if (termina_con(palabra, "azas")) return 2;
    if (termina_con(palabra, "ote")) return 1;
    if (termina_con(palabra, "ota")) return 1;
    if (termina_con(palabra, "otes")) return 1;
    if (termina_con(palabra, "otas")) return 1;
    if (termina_con(palabra, "ito")) return -1;
    if (termina_con(palabra, "ita")) return -1;
    if (termina_con(palabra, "itos")) return -1;
    if (termina_con(palabra, "itas")) return -1;
    if (termina_con(palabra, "illo")) return -1;
    if (termina_con(palabra, "illa")) return -1;
    if (termina_con(palabra, "illos")) return -1;
    if (termina_con(palabra, "illas")) return -1;
    if (termina_con(palabra, "ico")) return -1;
    if (termina_con(palabra, "ica")) return -1;
    if (termina_con(palabra, "icos")) return -1;
    if (termina_con(palabra, "icas")) return -1;
    if (termina_con(palabra, "uelo")) return -1;
    if (termina_con(palabra, "uela")) return -1;
    if (termina_con(palabra, "uelos")) return -1;
    if (termina_con(palabra, "uelas")) return -1;
    return 0;
}

static clase_palabra detectar_clase(const char *palabra) {
    size_t l;
    if (!palabra) return CLASE_NINGUNA;
    l = strlen(palabra);
    if (l < 2) return CLASE_NINGUNA;
    if (termina_con(palabra, "mente")) return CLASE_ADVERBIO;
    if (termina_con(palabra, "ando") || termina_con(palabra, "iendo") || termina_con(palabra, "yendo")) return CLASE_VERBO;
    if (termina_con(palabra, "amos") || termina_con(palabra, "emos") || termina_con(palabra, "imos")) return CLASE_VERBO;
    if (termina_con(palabra, "aban") || termina_con(palabra, "ían") || termina_con(palabra, "ian")) return CLASE_VERBO;
    if (termina_con(palabra, "aste") || termina_con(palabra, "iste") || termina_con(palabra, "aron") || termina_con(palabra, "ieron")) return CLASE_VERBO;
    if (termina_con(palabra, "aré") || termina_con(palabra, "eré") || termina_con(palabra, "iré")) return CLASE_VERBO;
    if (termina_con(palabra, "ará") || termina_con(palabra, "erá") || termina_con(palabra, "irá")) return CLASE_VERBO;
    if (termina_con(palabra, "aría") || termina_con(palabra, "ería") || termina_con(palabra, "iría")) return CLASE_VERBO;
    if (termina_con(palabra, "ciones") || termina_con(palabra, "siones")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "ción") || termina_con(palabra, "cion")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "sión") || termina_con(palabra, "sion")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "miento")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "dad") || termina_con(palabra, "tad") || termina_con(palabra, "tud")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "ncia")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "ismo")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "ista")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "aje")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "ura")) return CLASE_SUSTANTIVO;
    if (termina_con(palabra, "ero") || termina_con(palabra, "era")) return CLASE_SUSTANTIVO;
    if (l >= 7 && (termina_con(palabra, "ado") || termina_con(palabra, "ido"))) return CLASE_ADJETIVO;
    if (l >= 7 && (termina_con(palabra, "ada") || termina_con(palabra, "ida"))) return CLASE_ADJETIVO;
    if (l >= 5 && (termina_con(palabra, "erto") || termina_con(palabra, "erta"))) return CLASE_ADJETIVO;
    if (l >= 5 && (termina_con(palabra, "elto") || termina_con(palabra, "elta"))) return CLASE_ADJETIVO;
    if (termina_con(palabra, "oso") || termina_con(palabra, "osa")) return CLASE_ADJETIVO;
    if (termina_con(palabra, "ivo") || termina_con(palabra, "iva")) return CLASE_ADJETIVO;
    if (termina_con(palabra, "able") || termina_con(palabra, "ible")) return CLASE_ADJETIVO;
    if (termina_con(palabra, "ante") || termina_con(palabra, "ente")) return CLASE_ADJETIVO;
    if (l >= 4 && (termina_con(palabra, "al") || termina_con(palabra, "ual"))) return CLASE_ADJETIVO;
    if (l >= 4 && (termina_con(palabra, "ar") || termina_con(palabra, "er") || termina_con(palabra, "ir"))) return CLASE_VERBO;
    if (l >= 4 && (termina_con(palabra, "ía") || termina_con(palabra, "ia"))) return CLASE_VERBO;
    return CLASE_NINGUNA;
}

static const regla_dominio *buscar_palabra_clave(const char *palabra) {
    size_t i;
    size_t n = sizeof(palabras_clave) / sizeof(palabras_clave[0]);
    for (i = 0; i < n; i++) {
        if (texto_igual(palabra, palabras_clave[i].patron)) return &palabras_clave[i];
    }
    return NULL;
}

static const regla_dominio *buscar_raiz(const char *palabra) {
    size_t i;
    size_t n = sizeof(raices) / sizeof(raices[0]);
    size_t lpal;
    const regla_dominio *mejor = NULL;
    size_t mejor_l = 0;
    if (!palabra) return NULL;
    lpal = strlen(palabra);
    for (i = 0; i < n; i++) {
        size_t lr = strlen(raices[i].patron);
        if (lr < 3) continue;
        if (lr < 4 && lpal > lr + 4) continue;
        if (!empieza_con(palabra, raices[i].patron)) continue;
        if (lr > mejor_l) {
            mejor = &raices[i];
            mejor_l = lr;
        }
    }
    return mejor;
}

static int limitar_intensidad(int valor) {
    if (valor < 0) return 0;
    if (valor > 3) return 3;
    return valor;
}

static void limpiar_palabra(const char *entrada, char *salida, size_t capacidad) {
    size_t i = 0;
    size_t j = 0;
    if (!salida || capacidad == 0) return;
    salida[0] = 0;
    if (!entrada) return;
    while (entrada[i] && es_espacio((unsigned char)entrada[i])) i++;
    while (entrada[i] && j + 1 < capacidad) {
        unsigned char c = (unsigned char)entrada[i];
        if (es_espacio(c)) break;
        salida[j++] = (char)c;
        i++;
    }
    salida[j] = 0;
}

const char *nombre_dominio_poetico(dominio_poetico dominio) {
    switch (dominio) {
        case DOMINIO_AGUA: return "agua";
        case DOMINIO_FUEGO: return "fuego";
        case DOMINIO_AIRE: return "aire";
        case DOMINIO_TIERRA: return "tierra";
        case DOMINIO_LUZ: return "luz";
        case DOMINIO_SOMBRA: return "sombra";
        case DOMINIO_CUERPO: return "cuerpo";
        case DOMINIO_EMOCION: return "emoción";
        case DOMINIO_MOVIMIENTO: return "movimiento";
        case DOMINIO_TIEMPO: return "tiempo";
        case DOMINIO_SONIDO: return "sonido";
        case DOMINIO_FORMA: return "forma";
        case DOMINIO_VIDA: return "vida";
        case DOMINIO_MUERTE: return "muerte";
        case DOMINIO_NINGUNO:
        default: return "ninguno";
    }
}

const char *nombre_clase_palabra(clase_palabra clase) {
    switch (clase) {
        case CLASE_SUSTANTIVO: return "sustantivo";
        case CLASE_VERBO: return "verbo";
        case CLASE_ADJETIVO: return "adjetivo";
        case CLASE_ADVERBIO: return "adverbio";
        case CLASE_OTRO: return "otro";
        case CLASE_NINGUNA:
        default: return "ninguna";
    }
}

const char *nombre_numero_palabra(numero_palabra numero) {
    switch (numero) {
        case NUMERO_SINGULAR: return "singular";
        case NUMERO_PLURAL: return "plural";
        case NUMERO_INDEFINIDO:
        default: return "indefinido";
    }
}

rasgos_poeticos clasificar_palabra(const char *palabra) {

    rasgos_poeticos r;
    char limpia[256];
    char minuscula[256];
    const regla_dominio *clave;
    const regla_dominio *raiz;
    int base;
    int delta;

    r.dominio = DOMINIO_NINGUNO;
    r.clase = CLASE_NINGUNA;
    r.numero = NUMERO_INDEFINIDO;
    r.intensidad = 0;

    limpiar_palabra(palabra, limpia, sizeof(limpia));
    if (limpia[0] == 0) return r;

    copiar_minuscula(limpia, minuscula, sizeof(minuscula));

    r.numero = detectar_numero(minuscula);
    r.clase = detectar_clase(minuscula);
    delta = detectar_intensidad_sufijo(minuscula);

    clave = buscar_palabra_clave(minuscula);
    if (!clave) clave = buscar_palabra_clave(limpia);
    raiz = NULL;
    if (clave) {
        r.dominio = clave->dominio;
        base = clave->intensidad;
        if (r.clase == CLASE_NINGUNA) r.clase = CLASE_SUSTANTIVO;
    } else {
        raiz = buscar_raiz(minuscula);
        if (raiz) {
            r.dominio = raiz->dominio;
            base = raiz->intensidad;
            if (r.clase == CLASE_NINGUNA) r.clase = CLASE_SUSTANTIVO;
        } else {
            base = 0;
        }
    }

    r.intensidad = limitar_intensidad(base + delta);
    if (r.dominio == DOMINIO_NINGUNO && r.clase == CLASE_NINGUNA && delta != 0) {
        r.clase = CLASE_ADJETIVO;
    }
    if (r.dominio == DOMINIO_NINGUNO && r.clase == CLASE_NINGUNA && r.numero == NUMERO_SINGULAR) {
        r.clase = CLASE_OTRO;
    }

    return r;
}

rasgos_poeticos clasificar_palabra_poetica(const char *palabra) {
    return clasificar_palabra(palabra);
}
