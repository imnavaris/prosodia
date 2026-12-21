# AGENTS.md

Guía operativa para agentes en Prosodia.

## Restricciones duras

- Linux x86-64 únicamente. C11, ensamblador GNU, `sh`. Sin Python.
- Código, identificadores, diagnósticos y documentos en español.
- Compilación determinista: misma fuente, léxicos y runtime producen los mismos bytes.
- El compilador es autohospedado: etapas 2 y 3 idénticas byte a byte.
- Nunca hay error de sintaxis ni de ejecución por datos.
- Cada palabra del léxico tiene descriptor semántico único.
- El runtime solo expone primitivas; nada visual ni sonoro prefijado.
- No versionar `prosodia`, `binarios/`, `salida/` ni temporales.

## Verificación

```sh
./construir
./probar
./herramientas/verificar.sh
```
