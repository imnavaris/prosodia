# Léxico de Prosodia

`lexico.bin` contiene 574.510 formas plegadas derivadas de SpanishForge `phrases-data`.

- `forms-table` (`forms-table.txt.gz`): 601.129 formas flexionadas y 51.518 lemas. Licencia CC BY-SA 4.0. Atribución: tablas de flexión derivadas de English Wiktionary mediante wiktextract / kaikki.org. SHA-256 `81828c3f74d0483fe1595432c5a002925462d5e3fa74a7b6d390d9a2520aca07`.
- `releases/phrases.json.zip`: 4.700 entradas con adverbios, preposiciones, pronombres, conjunciones, determinantes, interjecciones y numerales que no están en la tabla de flexión. Licencia CC BY-SA 4.0. Incluye la lista de frecuencia derivada de hermitdave/FrequencyWords (CC BY-SA 4.0), construida desde OpenSubtitles 2018 vía OPUS. SHA-256 `437bf8433fb27ff047e6591441d97185a83952cefb996605fd902a66b2479bf2`.
- Tabla de lemas asociada: ODbL 1.0, derivada de michmech/lemmatization-lists.

Clasificación: verbo, sustantivo, adjetivo, adverbio y funcional. Los participios regulares generan también sus formas femeninas y plurales. El dominio visual se infiere del hash estable de la forma y de las tablas semánticas del intérprete.

Para regenerar:

    ./herramientas/actualizar_lexico.sh
