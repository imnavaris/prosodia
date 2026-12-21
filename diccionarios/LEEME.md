# Léxico de Prosodia

`lexico.bin` se deriva de SpanishForge `phrases-data` (`forms-table`), 601.129 formas flexionadas y 51.518 lemas en español.

- Fuente: https://github.com/SpanishForge/phrases-data
- Licencia de `forms-table`: CC BY-SA 4.0
- Atribución: tablas de flexión derivadas de English Wiktionary mediante wiktextract / kaikki.org.
- Tabla de lemas asociada: ODbL 1.0, derivada de michmech/lemmatization-lists.
- Archivo fuente verificado: `forms-table.txt.gz` SHA-256 `81828c3f74d0483fe1595432c5a002925462d5e3fa74a7b6d390d9a2520aca07`.
- Clasificación: verbo, sustantivo y adjetivo desde la tabla; el dominio visual se infiere del hash estable de la forma y de las tablas semánticas del intérprete.

Para regenerar:

    ./herramientas/actualizar_lexico.sh
