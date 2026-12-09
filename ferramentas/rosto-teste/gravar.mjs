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

import http from 'node:http';
import fsp from 'node:fs/promises';
import fs from 'node:fs';
import path from 'node:path';
import { execSync } from 'node:child_process';
import { fileURLToPath, pathToFileURL } from 'node:url';

const RAIZ = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const NEBULOSA = path.resolve(process.argv[2] || path.join(RAIZ, '..', 'NEBULOSA- MOTOR DE FACES', 'Nebulosa-motor-de-rostos-'));
const ROSTO = { codigo: 'AB-3F9C-21E7-P', arquetipo: 'equilibrado', edicao: 'petg' };
const TAM_PLACA = 240;

const { chromium } = await import(pathToFileURL(path.join(NEBULOSA, 'node_modules', 'playwright', 'index.mjs')).href);

function versaoNebulosa() {
  let commit = '?', versao = '?';
  try { commit = execSync('git rev-parse --short HEAD', { cwd: NEBULOSA }).toString().trim(); } catch {}
  try { versao = fs.readFileSync(path.join(NEBULOSA, 'CHANGELOG.md'), 'utf8').match(/^## \[(\d+\.\d+\.\d+)\]/m)[1]; } catch {}
  return { commit, versao };
}

function abrirServidor() {
  return new Promise(pronto => {
    const srv = http.createServer(async (req, resp) => {
      try {
        const url = new URL(req.url, 'http://local');
        let arq = path.normalize(path.join(NEBULOSA, decodeURIComponent(url.pathname)));
        if (!arq.startsWith(NEBULOSA)) { resp.writeHead(403).end(); return; }
        if ((await fsp.stat(arq)).isDirectory()) arq = path.join(arq, 'index.html');
        const tipo = arq.endsWith('.html') ? 'text/html; charset=utf-8' : arq.endsWith('.js') ? 'text/javascript' : 'application/octet-stream';
        resp.writeHead(200, { 'Content-Type': tipo }).end(await fsp.readFile(arq));
      } catch { resp.writeHead(404).end(); }
    });
    srv.listen(0, '127.0.0.1', () => pronto(srv));
  });
}

// Roda dentro da página do editor. Devolve as operações de desenho e os pixels de referência.
function gravarNaPagina([cena, rosto, tamPlaca]) {
  saveSP();
  const SP = JSON.parse(localStorage.getItem('nebulosaSP'));
  performance.now = () => 0;  // congela os efeitos das formas desenhadas, como no teste dourado
  const hex = rosto.codigo.replace(/^AB-/, '').slice(0, 9).replace('-', '');
  if (fmtCode(hex) !== rosto.codigo) throw new Error('código inválido: ' + rosto.codigo);
  const ph = phenotype(genome(hex, SP), rosto.arquetipo, rosto.edicao, SP, 1);
  const desenharRosto = (ctx, tam) => drawFace(ctx, tam, ph.base, ph, 0, 1, 0, staticMorph(ph));
  // Cartela de teste: só canvas puro, para conferir traço, transparência e recorte.
  const desenharCartela = (c, tam) => {
    const T = 2 * Math.PI;
    c.setTransform(tam / 412, 0, 0, tam / 412, 0, 0);
    c.fillStyle = '#1b1f3b'; c.fillRect(0, 0, 412, 412);
    c.lineCap = 'round'; c.lineJoin = 'round'; c.strokeStyle = '#f2eee6';
    [0.6, 1.5, 3, 6, 10, 16].forEach((w, i) => { c.lineWidth = w; c.beginPath(); c.moveTo(110, 90 + i * 26); c.lineTo(210, 80 + i * 28); c.stroke(); });
    c.lineCap = 'butt'; c.strokeStyle = '#f0a35a'; c.lineWidth = 12;
    c.beginPath(); c.moveTo(110, 250); c.lineTo(210, 238); c.stroke();
    c.lineCap = 'round'; c.strokeStyle = '#7fd1c7'; c.lineWidth = 8;
    c.beginPath(); c.moveTo(100, 300); for (let i = 1; i <= 6; i++) c.lineTo(100 + i * 20, i % 2 ? 275 : 305); c.stroke();
    c.strokeStyle = '#f078a0'; c.lineWidth = 5; c.beginPath(); c.arc(290, 120, 40, 0, T); c.stroke();
    c.globalAlpha = 0.5;
    for (const [k, x, y] of [['#ff4d4d', 275, 200], ['#4dff88', 310, 200], ['#4d8cff', 292, 230]]) { c.fillStyle = k; c.beginPath(); c.arc(x, y, 28, 0, T); c.fill(); }
    c.globalAlpha = 1;
    c.save(); c.beginPath(); c.arc(285, 300, 45, 0, T); c.clip();
    for (let i = -6; i <= 6; i++) { c.fillStyle = i % 2 ? '#ffd166' : '#3a86ff'; c.beginPath(); c.moveTo(240 + i * 14, 250); c.lineTo(250 + i * 14, 250); c.lineTo(310 + i * 14, 355); c.lineTo(300 + i * 14, 355); c.closePath(); c.fill(); }
    c.save(); c.beginPath(); c.ellipse(285, 300, 55, 20, 0.5, 0, T); c.clip();
    c.globalAlpha = 0.7; c.fillStyle = '#1b1f3b'; c.fillRect(220, 240, 130, 130); c.globalAlpha = 1;
    c.restore(); c.restore();
    c.fillStyle = '#c3a6ff'; c.beginPath();
    for (let i = 0; i < 5; i++) { const a = -Math.PI / 2 + i * 4 * Math.PI / 5; c[i ? 'lineTo' : 'moveTo'](150 + 28 * Math.cos(a), 350 + 28 * Math.sin(a)); }
    c.closePath(); c.fill();
    c.fillStyle = '#9be564'; c.beginPath();
    c.moveTo(195, 340); c.lineTo(240, 340); c.lineTo(240, 385); c.lineTo(195, 385); c.closePath();
    c.moveTo(205, 350); c.lineTo(205, 375); c.lineTo(230, 375); c.lineTo(230, 350); c.closePath();
    c.fill();
  };
  const desenhar = cena === 'cartela' ? desenharCartela : desenharRosto;

  // ---------- gravador: um canvas falso que anota tudo ----------
  const TOL = 0.02;  // erro máximo ao trocar curva por polígono, em unidades do editor (412)
  const ops = [], recortes = [], avisos = [];
  let st = { m: [1, 0, 0, 1, 0, 0], fill: '#000000', stroke: '#000000', lw: 1, cap: 'butt', join: 'miter', alfa: 1, rec: [] };
  const pilha = [];
  let caminho = [], atual = null;
  const ap = (x, y) => { const m = st.m; return [m[0] * x + m[2] * y + m[4], m[1] * x + m[3] * y + m[5]]; };
  const escala = () => Math.sqrt(Math.abs(st.m[0] * st.m[3] - st.m[1] * st.m[2]));
  const mul = (a, b) => [a[0] * b[0] + a[2] * b[1], a[1] * b[0] + a[3] * b[1], a[0] * b[2] + a[2] * b[3], a[1] * b[2] + a[3] * b[3], a[0] * b[4] + a[2] * b[5] + a[4], a[1] * b[4] + a[3] * b[5] + a[5]];
  const novoSub = p => { atual = { pts: [p], fechado: false }; caminho.push(atual); };
  const linha = p => { if (!atual) novoSub(p); else atual.pts.push(p); };
  const curva = (cx, cy, rx, ry, rot, a0, a1, ccw) => {
    const T = 2 * Math.PI;
    let varre;
    if (!ccw) { varre = a1 - a0; if (varre >= T) varre = T; else { varre %= T; if (varre < 0) varre += T; } }
    else { varre = a1 - a0; if (-varre >= T) varre = -T; else { varre %= T; if (varre > 0) varre -= T; } }
    const r = Math.max(rx, ry) * escala();
    const passo = r > TOL ? 2 * Math.acos(Math.max(-1, 1 - TOL / r)) : Math.PI / 2;
    const n = Math.max(4, Math.ceil(Math.abs(varre) / passo));
    const cr = Math.cos(rot), sr = Math.sin(rot);
    for (let i = 0; i <= n; i++) {
      const a = a0 + varre * i / n, ex = rx * Math.cos(a), ey = ry * Math.sin(a);
      linha(ap(cx + ex * cr - ey * sr, cy + ex * sr + ey * cr));
    }
  };
  const copiaCaminho = () => caminho.filter(s => s.pts.length > 1).map(s => ({ pts: s.pts.slice(), fechado: s.fechado }));
  const cor = s => {
    if (/^#[0-9a-f]{6}$/i.test(s)) return s.toLowerCase();
    if (/^#[0-9a-f]{3}$/i.test(s)) return '#' + [...s.slice(1)].map(c => c + c).join('').toLowerCase();
    throw new Error('cor que o gravador não entende: ' + s);
  };
  const conhecidos = {
    save() { pilha.push({ ...st, m: st.m.slice(), rec: st.rec.slice() }); },
    restore() { if (pilha.length) st = pilha.pop(); },
    setTransform(a, b, c, d, e, f) { st.m = [a, b, c, d, e, f]; },
    translate(x, y) { st.m = mul(st.m, [1, 0, 0, 1, x, y]); },
    rotate(a) { const c = Math.cos(a), s = Math.sin(a); st.m = mul(st.m, [c, s, -s, c, 0, 0]); },
    scale(x, y) { st.m = mul(st.m, [x, 0, 0, y, 0, 0]); },
    beginPath() { caminho = []; atual = null; },
    moveTo(x, y) { novoSub(ap(x, y)); },
    lineTo(x, y) { linha(ap(x, y)); },
    closePath() { if (atual) { atual.fechado = true; novoSub(atual.pts[0]); } },
    arc(x, y, r, a0, a1, ccw) { curva(x, y, r, r, 0, a0, a1, !!ccw); },
    ellipse(x, y, rx, ry, rot, a0, a1, ccw) { curva(x, y, rx, ry, rot, a0, a1, !!ccw); },
    rect(x, y, w, h) { novoSub(ap(x, y)); linha(ap(x + w, y)); linha(ap(x + w, y + h)); linha(ap(x, y + h)); conhecidos.closePath(); },
    fillRect(x, y, w, h) {
      ops.push({ tipo: 'preencher', cor: cor(st.fill), alfa: st.alfa, rec: st.rec.slice(),
        contornos: [{ pts: [ap(x, y), ap(x + w, y), ap(x + w, y + h), ap(x, y + h)], fechado: true }] });
    },
    fill(regra) {
      if (regra && regra !== 'nonzero') avisos.push('fill com regra ' + regra);
      ops.push({ tipo: 'preencher', cor: cor(st.fill), alfa: st.alfa, rec: st.rec.slice(), contornos: copiaCaminho() });
    },
    stroke() {
      if (st.join !== 'round') avisos.push('traço com canto ' + st.join + ' (a placa desenha redondo)');
      if (st.cap === 'square') avisos.push('traço com ponta square (a placa desenha reta)');
      ops.push({ tipo: 'tracar', cor: cor(st.stroke), alfa: st.alfa, rec: st.rec.slice(), largura: st.lw * escala(),
        redonda: st.cap === 'round', contornos: copiaCaminho() });
    },
    clip(regra) {
      if (regra && regra !== 'nonzero') avisos.push('clip com regra ' + regra);
      recortes.push(copiaCaminho().map(s => ({ ...s, fechado: true })));
      st.rec = [...st.rec, recortes.length - 1];
    },
  };
  const props = { fillStyle: 'fill', strokeStyle: 'stroke', lineWidth: 'lw', lineCap: 'cap', lineJoin: 'join', globalAlpha: 'alfa' };
  const ignorados = new Set(['canvas']);
  const falso = new Proxy({}, {
    get(_, k) {
      if (k in conhecidos) return conhecidos[k];
      if (k in props) return st[props[k]];
      if (ignorados.has(k)) return undefined;
      throw new Error('o gravador ainda não sabe fazer ctx.' + String(k));
    },
    set(_, k, v) {
      if (k in props) { st[props[k]] = v; return true; }
      throw new Error('o gravador ainda não sabe mudar ctx.' + String(k));
    },
  });
  desenhar(falso, 412);

  // ---------- referência: o editor de verdade, no tamanho da placa, com os cantos pretos ----------
  const cv = document.createElement('canvas');
  cv.width = cv.height = tamPlaca;
  const c = cv.getContext('2d');
  c.fillStyle = '#000'; c.fillRect(0, 0, tamPlaca, tamPlaca);
  c.beginPath(); c.arc(tamPlaca / 2, tamPlaca / 2, tamPlaca / 2, 0, 2 * Math.PI); c.clip();
  desenhar(c, tamPlaca);
  const px = c.getImageData(0, 0, tamPlaca, tamPlaca).data;
  const rgb = [];
  for (let i = 0; i < px.length; i += 4) rgb.push(px[i], px[i + 1], px[i + 2]);
  // ---------- autoconferência: o navegador redesenha a partir do que foi gravado ----------
  // Se o gravador perdeu alguma coisa, este desenho sai diferente do desenho direto.
  const cv2 = document.createElement('canvas');
  cv2.width = cv2.height = tamPlaca;
  const c2 = cv2.getContext('2d');
  c2.fillStyle = '#000'; c2.fillRect(0, 0, tamPlaca, tamPlaca);
  c2.beginPath(); c2.arc(tamPlaca / 2, tamPlaca / 2, tamPlaca / 2, 0, 2 * Math.PI); c2.clip();
  const k = tamPlaca / 412;
  c2.setTransform(k, 0, 0, k, 0, 0);
  const tracarCaminho = subs => { c2.beginPath(); for (const s of subs) { s.pts.forEach(([x, y], i) => i ? c2.lineTo(x, y) : c2.moveTo(x, y)); if (s.fechado) c2.closePath(); } };
  for (const o of ops) {
    c2.save();
    for (const r of o.rec) { tracarCaminho(recortes[r]); c2.clip(); }
    c2.globalAlpha = o.alfa;
    tracarCaminho(o.contornos);
    if (o.tipo === 'tracar') { c2.lineWidth = o.largura; c2.lineJoin = 'round'; c2.lineCap = o.redonda ? 'round' : 'butt'; c2.strokeStyle = o.cor; c2.stroke(); }
    else { c2.fillStyle = o.cor; c2.fill(); }
    c2.restore();
  }
  const px2 = c2.getImageData(0, 0, tamPlaca, tamPlaca).data;
  let piorReplay = 0;
  const rgbReplay = [];
  for (let i = 0; i < px.length; i++) if (i % 4 !== 3) { piorReplay = Math.max(piorReplay, Math.abs(px[i] - px2[i])); rgbReplay.push(px2[i]); }

  delete performance.now;
  return { ops, recortes, avisos, png: cv.toDataURL('image/png'), rgb, nivel: ph.tier, piorReplay, rgbReplay };
}

// ---------- escreve o arquivo C++ ----------
function gerarCabecalho(dados, origem, nome, descricao) {
  const f = v => { const s = (Math.round(v * 1000) / 1000).toString(); return s.includes('.') || s.includes('e') ? s + 'f' : s + '.f'; };
  const pontos = [], contornos = [], caminhos = [];
  const addCaminho = subs => {
    const c0 = contornos.length;
    for (const s of subs) {
      let pts = s.pts;
      // o closePath e o arco completo repetem o primeiro ponto no fim; o desenhador fecha sozinho
      if (s.fechado && pts.length > 2 && Math.hypot(pts[0][0] - pts.at(-1)[0], pts[0][1] - pts.at(-1)[1]) < 1e-6) pts = pts.slice(0, -1);
      contornos.push(`{PONTOS + ${pontos.length}, ${pts.length}, ${s.fechado ? 'true' : 'false'}}`);
      for (const [x, y] of pts) pontos.push(`{${f(x)}, ${f(y)}}`);
    }
    caminhos.push(`{${c0}, ${contornos.length - c0}}`);
    return caminhos.length - 1;
  };
  const idRecorte = dados.recortes.map(addCaminho);
  const formas = dados.ops.map(o => {
    const cam = addCaminho(o.contornos);
    const rgb = o.cor.slice(1);
    const recs = o.rec.map(i => idRecorte[i]);
    if (recs.length > 2) throw new Error('mais de 2 recortes numa forma');
    const larg = o.tipo === 'tracar' ? f(o.largura) : '0.f';
    return `    {${o.tipo === 'tracar' ? 'Tipo::Traco' : 'Tipo::Preencher'}, ${cam}, {0x${rgb.slice(0, 2)}, 0x${rgb.slice(2, 4)}, 0x${rgb.slice(4, 6)}}, ${f(o.alfa)}, ${larg}, ${o.redonda ? 'true' : 'false'}, ${recs.length}, {${[...recs, -1, -1].slice(0, 2).join(', ')}}},`;
  });
  return `// GERADO por ferramentas/rosto-teste/gravar.mjs. Não edite à mão: rode a ferramenta de novo.
// ${descricao}
// Gravado do editor Nebulosa ${origem.versao} (commit ${origem.commit}) em ${new Date().toISOString().slice(0, 10)}.
// Unidades do editor: quadrado de 412 x 412. A placa multiplica por largura / 412.
// ${dados.ops.length} formas, ${caminhos.length} caminhos, ${contornos.length} contornos, ${pontos.length} pontos.
#pragma once
#include "desenho.h"

namespace ${nome} {

using desenho::Tipo;

inline constexpr desenho::Ponto PONTOS[] = {
${pontos.map(p => '    ' + p + ',').join('\n')}
};

inline constexpr desenho::Contorno CONTORNOS[] = {
${contornos.map(c => '    ' + c + ',').join('\n')}
};

inline constexpr desenho::Caminho CAMINHOS[] = {
${caminhos.map(c => '    ' + c + ',').join('\n')}
};

inline constexpr desenho::Forma FORMAS[] = {
${formas.join('\n')}
};

inline constexpr desenho::Lista LISTA = {CONTORNOS, CAMINHOS, FORMAS, ${dados.ops.length}};

}  // namespace ${nome}
`;
}

const origem = versaoNebulosa();
const srv = await abrirServidor();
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
