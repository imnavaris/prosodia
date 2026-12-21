export const ENTRADA = 0x900000;
export const SALIDA = 0x110000;
export const LONGITUD_SALIDA = 0x200000;

export async function cargarProsodia(origen) {
  let bytes;
  if (typeof origen === 'string') {
    bytes = new Uint8Array(await (await fetch(origen)).arrayBuffer());
  } else if (origen instanceof ArrayBuffer) {
    bytes = new Uint8Array(origen);
  } else {
    bytes = origen;
  }
  const { instance } = await WebAssembly.instantiate(bytes, {});
  const memoria = instance.exports.memoria;
  const ejecutarModulo = instance.exports.ejecutar;
  return {
    memoria,
    ejecutar(entrada = new Uint8Array()) {
      const datos = typeof entrada === 'string' ? new TextEncoder().encode(entrada) : entrada;
      new Uint8Array(memoria.buffer, ENTRADA, datos.length).set(datos);
      const cantidad = ejecutarModulo(datos.length);
      return new Uint8Array(memoria.buffer, SALIDA, cantidad).slice();
    },
  };
}
