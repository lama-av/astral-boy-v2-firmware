// ferramentas/bichinho/exportar.mjs: exporta o bichinho do editor Nebulosa para o firmware (etapa 3).
//
// Abre o editor escondido (Playwright) e:
//   1. chama exportarToy() do editor (o mesmo do menu ⋯ > Exportar bichinho para o toy) e grava
//      firmware/main/bichinho_teste.h: formas, poses, cores e personalidade do bichinho;
//   2. desenha no editor uma lista de "casos" (cada pose parada e alguns instantes animados:
//      piscada, respiro, meio morph, olhar, rosto inteiro movido) e grava, para o teste no PC,
//      o que o editor mandou o canvas fazer (firmware/testes/pc/casos_editor.h) e os pixels
//      (firmware/testes/pc/saida/caso-N-240.rgb, pasta ignorada pelo git);
//   3. grava um print de cada pose em firmware/docs/etapa3/<pose>.png, para comparar com a placa.
//
// Uso (na raiz do repositório):
//   node ferramentas/bichinho/exportar.mjs "<pasta do repositório da Nebulosa>"
// A pasta da Nebulosa precisa ter o Playwright instalado (npm install lá dentro) e o editor
// precisa ter exportarToy (versão 0.13.0 ou mais nova).

import fsp from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { abrirPlaywright, versaoNebulosa, abrirServidor, gravarNaPagina, gerarCabecalho } from '../rosto-teste/gravador.mjs';

const RAIZ = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const NEBULOSA = path.resolve(process.argv[2] || path.join(RAIZ, '..', 'NEBULOSA- MOTOR DE FACES', 'Nebulosa-motor-de-rostos-'));
const ROSTO = { codigo: 'AB-3F9C-21E7-P', arquetipo: 'equilibrado', edicao: 'petg' };
const TAM_PLACA = 240;
const EIXOS = ['eyeW', 'eyeH', 'eyeGap', 'eyeY', 'eyeRound', 'eyeTilt', 'open', 'happy', 'amp', 'freq', 'spike', 'flow',
  'pupil', 'slit', 'gazeX', 'gazeY', 'mouthW', 'mouthOpen', 'mouthSmile', 'mouthY', 'third', 'blush'];
const fw = (...p) => path.join(RAIZ, 'firmware', ...p);

const { chromium } = await abrirPlaywright(NEBULOSA);

// Casos de teste. w = quanto de cada forma desenhada (olho, boca, pupila, bochecha) entra.
const W1 = [1, 1, 1, 1];
function casos(poses) {
  const L = poses.map(id => ({ pose: id, t: 0, bm: 1, bob: 0, w: W1, gx: null, gy: null, extras: null, print: true }));
  const tem = id => poses.includes(id);
  L.push({ pose: 'neutro', t: 1.37, bm: 1, bob: 0, w: W1, gx: null, gy: null, extras: null });
  L.push({ pose: 'neutro', t: 0.5, bm: 0.4, bob: 2, w: W1, gx: null, gy: null, extras: null });
  if (tem('feliz')) L.push({ pose: 'feliz', t: 0.8, bm: 1, bob: -1.5, w: W1, gx: 0.7, gy: -0.5, extras: null });
  if (tem('sono')) L.push({ pose: 'sono', t: 2.1, bm: 1, bob: 0, w: [0.5, 1, 1, 1], gx: null, gy: null, extras: null });
  if (tem('assustado')) L.push({ pose: 'assustado', t: 3.3, bm: 1, bob: 0, w: [1, 0.3, 0.6, 1], gx: -0.4, gy: 0.3, extras: null });
  L.push({ pose: 'neutro', t: 0.25, bm: 1, bob: 0, w: W1, gx: null, gy: null, extras: [14, -9, 0.9, 0.18, 1.6] });
  return L;
}

const f = v => { if (v == null) return 'NAN'; const s = String(+(+v).toPrecision(7)); return (/[.e]/.test(s) ? s : s + '.') + 'f'; };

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
  const temExportar = await page.evaluate(() => typeof exportarToy === 'function');
  if (!temExportar) throw new Error('este editor não tem exportarToy (precisa da versão 0.13.0 da Nebulosa ou mais nova)');

  // 1. o bichinho
  const hex = ROSTO.codigo.replace(/^AB-/, '').slice(0, 9).replace('-', '');
  const exp = await page.evaluate(([h, a, e]) => { const r = exportarToy(h, a, e); return { texto: r.texto, avisos: r.avisos }; },
    [hex, ROSTO.arquetipo, ROSTO.edicao]);
  for (const a of exp.avisos) console.log('AVISO do exportador: ' + a);
  await fsp.writeFile(fw('main', 'bichinho_teste.h'), exp.texto);
  console.log('bichinho: firmware/main/bichinho_teste.h');
  const poses = [...exp.texto.matchAll(/^\s+\{"([^"]+)", "/gm)].map(m => m[1]);

  // 2. os casos
  const L = casos(poses);
  const cabecalhos = [], linhas = [];
  await fsp.mkdir(fw('testes', 'pc', 'saida'), { recursive: true });
  await fsp.mkdir(fw('docs', 'etapa3'), { recursive: true });
  for (let i = 0; i < L.length; i++) {
    const k = L[i];
    const d = await page.evaluate(gravarNaPagina, [k, ROSTO, TAM_PLACA]);
    for (const a of new Set(d.avisos)) console.log(`AVISO (caso ${i}): ${a}`);
    const desc = `Caso ${i}: pose ${k.pose}, t ${k.t}, piscada ${k.bm}, respiro ${k.bob}, formas ${k.w.join('/')}` +
      `${k.gx != null ? `, olhar ${k.gx}/${k.gy}` : ''}${k.extras ? ', rosto movido ' + k.extras.join('/') : ''}.`;
    let h = gerarCabecalho(d, origem, `caso_${i}`, desc, 'ferramentas/bichinho/exportar.mjs');
    if (i) h = h.replace(/^[\s\S]*?#pragma once\n#include "desenho.h"\n/, '');  // um cabeçalho só no topo
    cabecalhos.push(h);
    const vEd = EIXOS.map(e => f(d.caso.v[e]));
    linhas.push(`    {"${k.pose}", ${f(k.t)}, ${f(k.bm)}, ${f(k.bob)}, {${k.w.map(f).join(', ')}}, ${f(k.gx)}, ${f(k.gy)}, ` +
      `${k.extras ? 'true' : 'false'}, {${(k.extras || [0, 0, 1, 0, 1]).map(f).join(', ')}},\n     {${vEd.join(', ')}},\n` +
      `     {${f(d.caso.X.x)}, ${f(d.caso.X.y)}, ${f(d.caso.X.s)}, ${f(d.caso.X.r)}, ${f(d.caso.X.fx)}}, &caso_${i}::LISTA},`);
    await fsp.writeFile(fw('testes', 'pc', 'saida', `caso-${i}-240.rgb`), Buffer.from(d.rgb));
    if (k.print) await fsp.writeFile(fw('docs', 'etapa3', `${k.pose}.png`), Buffer.from(d.png.split(',')[1], 'base64'));
    console.log(`caso ${i} (${k.pose}): ${d.ops.length} formas, ${d.recortes.length} recortes; autoconferência: pior ${d.piorReplay} de 255`);
  }
  const tabela = `
// ---- tabela dos casos ----
struct CasoEditor {
    const char* pose;
    float t, piscada, respiro;
    float w[4];               // olho, boca, pupila, bochecha
    float olhar_x, olhar_y;   // NAN = o da pose
    bool tem_extras;
    float extras[5];          // usado só se tem_extras
    float v_editor[22];       // os eixos que o editor usou (para conferir aplicar_pose)
    float extras_editor[5];   // o rosto inteiro que o editor usou
    const desenho::Lista* lista;  // o que o editor desenhou
};

inline const CasoEditor CASOS[] = {
${linhas.join('\n')}
};
inline constexpr int N_CASOS = ${L.length};
`;
  const topo = `#include <cmath>\n`;
  await fsp.writeFile(fw('testes', 'pc', 'casos_editor.h'), cabecalhos.join('\n').replace('#include "desenho.h"\n', '#include "desenho.h"\n' + topo) + tabela);
  console.log(`${L.length} casos: firmware/testes/pc/casos_editor.h, firmware/testes/pc/saida/caso-N-240.rgb, firmware/docs/etapa3/<pose>.png`);
  if (erros.length) console.log('Erros na página do editor:\n  ' + erros.join('\n  '));
  console.log(`Exportado do editor ${origem.versao} (${origem.commit}).`);
} finally {
  await browser.close();
  srv.close();
}
