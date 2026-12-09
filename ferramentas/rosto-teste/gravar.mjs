// ferramentas/rosto-teste/gravar.mjs — grava o rosto padrão do editor Nebulosa como dados para a placa.
//
// Etapa 2 do firmware. Abre o editor da Nebulosa escondido (Playwright), desenha o rosto
// AB-3F9C-21E7-P neutro e parado (o mesmo jeito do teste dourado da Nebulosa) e anota cada
// coisa que o editor manda o canvas fazer: polígonos, traços, cores, transparência e recortes.
// Arcos e elipses viram polígonos aqui, então a placa só precisa preencher polígonos.
//
// Também grava uma "cartela de teste" desenhada direto no canvas do navegador (traços, pontas,
// transparência, recorte dentro de recorte, buraco, estrela que cruza a si mesma), que só o teste
// no PC usa, para conferir o que o rosto padrão não usa.
//
// Gera:
//   firmware/main/rosto_teste.h               o rosto como dados C++ (unidades do editor: quadrado de 412)
//   firmware/docs/etapa2-editor-240.png       print do editor no tamanho da dev240, com os cantos pretos
//   firmware/testes/pc/rosto-240.rgb          os mesmos pixels, crus, para o teste no PC comparar
//   firmware/testes/pc/cartela.h              a cartela como dados C++
//   firmware/testes/pc/cartela-240.png e .rgb a cartela desenhada pelo navegador
//
// Uso (na raiz do repositório):
//   node ferramentas/rosto-teste/gravar.mjs "<pasta do repositório da Nebulosa>"
// A pasta da Nebulosa precisa ter o Playwright instalado (npm install lá dentro).

import fsp from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { abrirPlaywright, versaoNebulosa, abrirServidor, gravarNaPagina, gerarCabecalho } from './gravador.mjs';

const RAIZ = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const NEBULOSA = path.resolve(process.argv[2] || path.join(RAIZ, '..', 'NEBULOSA- MOTOR DE FACES', 'Nebulosa-motor-de-rostos-'));
const ROSTO = { codigo: 'AB-3F9C-21E7-P', arquetipo: 'equilibrado', edicao: 'petg' };
const TAM_PLACA = 240;

const { chromium } = await abrirPlaywright(NEBULOSA);

const origem = versaoNebulosa(NEBULOSA);
const srv = await abrirServidor(NEBULOSA);
const browser = await chromium.launch();
try {
  const ctx = await browser.newContext({ viewport: { width: 1280, height: 800 }, deviceScaleFactor: 1 });
  const page = await ctx.newPage();
  const erros = [];
  page.on('pageerror', e => erros.push(e.message));
  await page.goto(`http://127.0.0.1:${srv.address().port}/editor/index.html`, { waitUntil: 'load' });
  await page.waitForFunction(() => typeof drawFace === 'function' && typeof saveSP === 'function', null, { timeout: 15000 });
  await page.waitForTimeout(400);
  const escrever = async (cena, arqH, nome, descricao, arqPng, arqRgb) => {
    const dados = await page.evaluate(gravarNaPagina, [cena, ROSTO, TAM_PLACA]);
    for (const a of new Set(dados.avisos)) console.log(`AVISO (${cena}): ${a}`);
    for (const arq of [arqH, arqPng, arqRgb]) await fsp.mkdir(path.dirname(arq), { recursive: true });
    await fsp.writeFile(arqH, gerarCabecalho(dados, origem, nome, descricao.replace('NIVEL', dados.nivel)));
    await fsp.writeFile(arqPng, Buffer.from(dados.png.split(',')[1], 'base64'));
    await fsp.writeFile(arqRgb, Buffer.from(dados.rgb));
    // para diagnóstico: o redesenho do navegador a partir dos dados gravados (pasta ignorada pelo git)
    const pastaDiag = path.join(path.dirname(arqRgb), 'saida');
    await fsp.mkdir(pastaDiag, { recursive: true });
    await fsp.writeFile(path.join(pastaDiag, `${cena}-redesenho-240.rgb`), Buffer.from(dados.rgbReplay));
    console.log(`${cena}: ${dados.ops.length} formas, ${dados.recortes.length} recortes; ` +
      `autoconferência (navegador redesenhando o que foi gravado): pior diferença ${dados.piorReplay} de 255`);
    for (const arq of [arqH, arqPng, arqRgb]) console.log('  ' + path.relative(RAIZ, arq));
  };
  const fw = (...p) => path.join(RAIZ, 'firmware', ...p);
  await escrever('rosto', fw('main', 'rosto_teste.h'), 'rosto_teste',
    `Rosto ${ROSTO.codigo} (${ROSTO.arquetipo}, ${ROSTO.edicao}, nível NIVEL), neutro e parado, como no teste dourado da Nebulosa.`,
    fw('docs', 'etapa2-editor-240.png'), fw('testes', 'pc', 'rosto-240.rgb'));
  await escrever('cartela', fw('testes', 'pc', 'cartela.h'), 'cartela',
    'Cartela de teste do desenhador: traços, pontas, transparência, recorte duplo, buraco e estrela.',
    fw('testes', 'pc', 'cartela-240.png'), fw('testes', 'pc', 'cartela-240.rgb'));
  if (erros.length) console.log('Erros na página do editor:\n  ' + erros.join('\n  '));
  console.log(`Gravado do editor ${origem.versao} (${origem.commit}).`);
} finally {
  await browser.close();
  srv.close();
}
