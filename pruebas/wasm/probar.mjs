import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { cargarProsodia } from '../../nucleo/wasm/puente.js';

const raiz = resolve(dirname(fileURLToPath(import.meta.url)), '../..');
const carpeta = mkdtempSync(join(tmpdir(), 'prosodia-wasm-'));
const consola = join(raiz, 'prosodia');
const compilar = (fuente, destino, formato) => {
  execFileSync(consola, ['compilar', join(raiz, fuente), '--destino', formato, '--salida', destino], { cwd: raiz });
};
try {
  const ronda = join(carpeta, 'ronda.wasm');
  const copia = join(carpeta, 'ronda-copia.wasm');
  compilar('ejemplos/ronda.prs', ronda, 'wasm');
  compilar('ejemplos/ronda.prs', copia, 'wasm');
  assert.deepEqual(readFileSync(ronda), readFileSync(copia), 'emisión WebAssembly no determinista');
  const moduloRonda = await cargarProsodia(readFileSync(ronda));
  const salidaRonda = new TextDecoder().decode(moduloRonda.ejecutar(''));
  assert.equal(salidaRonda, 'Canta la luz sobre el río.\n'.repeat(3));

  const nucleoWasm = join(carpeta, 'nucleo.wasm');
  const nucleoNativo = join(carpeta, 'nucleo.elf');
  compilar('binarios/nucleo.prs', nucleoWasm, 'wasm');
  compilar('binarios/nucleo.prs', nucleoNativo, 'nativo');
  const moduloNucleo = await cargarProsodia(readFileSync(nucleoWasm));
  const fuente = readFileSync(join(raiz, 'binarios/nucleo.prs'));
  const salidaNucleo = moduloNucleo.ejecutar(fuente);
  assert.equal(Buffer.compare(Buffer.from(salidaNucleo), readFileSync(nucleoNativo)), 0, 'el compilador en WebAssembly difiere del nativo');
  assert.equal(salidaNucleo[0], 0x7f);
  console.log('WASM: ronda ejecutada, emisión determinista y autocompilación idéntica al ELF nativo.');
} finally {
  rmSync(carpeta, { recursive: true, force: true });
}
