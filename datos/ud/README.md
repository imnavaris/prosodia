# datos/ud — morfología UD español

Fuente: treebanks UD en español, formato CoNLL-U, procesados el 2026-12-21.

| Treebank | Repo | Commit | Split |
|---|---|---|---|
| AnCora | UD_Spanish-AnCora | 3ea1f74 | train + dev + test |
| GSD | UD_Spanish-GSD | 1b694f5 | train + dev + test |
| COSER | UD_Spanish-COSER | f29a796 | test |
| PUD | UD_Spanish-PUD | 60d321d | test |

No existe treebank UD español "SEA" en Universal Dependencies; los cuatro de
arriba son todos los disponibles.

## Formato

`tokens.tsv`: TSV con encabezado, una línea por tipo de token único.

```
palabra	lemma	upos	feats	numero
```

- `palabra`: forma superficial del token, verbatim.
- `lemma`: lema UD.
- `upos`: etiqueta UD de categoría gramatical.
- `feats`: rasgos morfologicos UD, separados por `|`, verbatim de CoNLL-U
  (`_` cuando el token no trae rasgos).
- `numero`: `Singular` o `Plural` según `Number=Sing`/`Number=Plur` en
  `feats`; vacío en el resto de los casos.

Deduplicado por tupla `(palabra, lemma, upos, feats)`: cada línea es un tipo
de token, no una ocurrencia. Del total de ~1.18M tokens CoNLL-U quedan
87.862 líneas. Se descartaron los tokens con `upos = _` (PUD los trae sin
anotar).

Generado desde los CoNLL-U oficiales de GitHub
(https://github.com/UniversalDependencies/).