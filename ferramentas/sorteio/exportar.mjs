// ferramentas/sorteio/exportar.mjs: exporta o pacote da espécie e o teste dourado do sorteio (etapa 6).
//
// Abre o editor Nebulosa escondido (Playwright) e:
//   1. chama exportarPacoteToy() e grava firmware/main/pacote_teste.h: genes, personalidade,
//      raridades, arquétipos, formas desenhadas e poses (tudo o que o sorteio precisa na placa);
//   2. chama douradoToy() para 1.000 DNAs (mais os 3 rostos de referência da Nebulosa), com os
//      7 arquétipos e as 2 edições, e grava firmware/testes/pc/dourado_sorteio.txt: o resultado
//      exato do editor para cada um. O teste no PC (teste_sorteio.cpp) refaz e compara.
//
// Uso (na raiz do repositório):
//   node ferramentas/sorteio/exportar.mjs "<pasta do repositório da Nebulosa>"
// O editor precisa ter exportarPacoteToy e douradoToy (Nebulosa 0.14.0 ou mais nova).

import fsp from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { abrirPlaywright, versaoNebulosa, abrirServidor } from '../rosto-teste/gravador.mjs';

const RAIZ = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const NEBULOSA = path.resolve(process.argv[2] || path.join(RAIZ, '..', 'NEBULOSA- MOTOR DE FACES', 'Nebulosa-motor-de-rostos-'));
const N_DNAS = 1000;
// Os rostos de referência da Nebulosa (tests/golden/README.md): cobrem ciclope e terceiro olho.
const REFERENCIA = [
  { hex: '3F9C21E7', arch: 'equilibrado', ed: 'petg' },
  { hex: '86B07A17', arch: 'ranzinza', ed: 'resina' },
  { hex: 'B072B51C', arch: 'curioso', ed: 'resina' },
];
const fw = (...p) => path.join(RAIZ, 'firmware', ...p);

const { chromium } = await abrirPlaywright(NEBULOSA);
const origem = versaoNebulosa(NEBULOSA);
const srv = await abrirServidor(NEBULOSA);
const browser = await chromium.launch();
try {
  const page = await browser.newPage();
  const erros = [];
  page.on('pageerror', e => erros.push(e.message));
  await page.goto(`http://127.0.0.1:${srv.address().port}/editor/index.html`, { waitUntil: 'load' });
  await page.waitForFunction(() => typeof drawFace === 'function' && typeof saveSP === 'function', null, { timeout: 15000 });
  await page.waitForTimeout(400);
  const tem = await page.evaluate(() => typeof exportarPacoteToy === 'function' && typeof douradoToy === 'function');
  if (!tem) throw new Error('este editor não tem exportarPacoteToy/douradoToy (precisa da Nebulosa 0.14.0 ou mais nova)');

  const r = await page.evaluate(([n, ref]) => {
    const pacote = exportarPacoteToy();
    saveSP();
    const SP = JSON.parse(localStorage.getItem('nebulosaSP'));
    const archs = Object.keys(SP.arquetipos), eds = ['petg', 'resina'];
    const lista = [...ref];
    for (let i = 0; i < n; i++)
      lista.push({ hex: hash32('dourado|' + i).toString(16).toUpperCase().padStart(8, '0'), arch: archs[i % archs.length], ed: eds[Math.floor(i / archs.length) % 2] });
    return { pacote: pacote.texto, linhas: douradoToy(lista) };
  }, [N_DNAS, REFERENCIA]);
  if (erros.length) throw new Error('erro na página do editor: ' + erros.join(' | '));

  await fsp.writeFile(fw('main', 'pacote_teste.h'), r.pacote);
  const niveis = {};
  for (const l of r.linhas) { const t = l.split(' ')[3]; niveis[t] = (niveis[t] || 0) + 1; }
  const cab = [
    `# GERADO por ferramentas/sorteio/exportar.mjs a partir do editor Nebulosa ${origem.versao} (commit ${origem.commit}). Não edite à mão.`,
    `# Teste dourado do sorteio: ${r.linhas.length} bichinhos (3 de referência + ${N_DNAS}), resultado exato do editor.`,
    `# Uma linha por bichinho: hex arquétipo edição nível | 22 eixos + fase | personalidade | cores | bochecha |`,
    `# ciclope terceiro escala-olho-d redondo-olho-d forma-boca | 4 lugares | formas (id, efeitos) | poses (4 formas cada).`,
  ];
  await fsp.writeFile(fw('testes', 'pc', 'dourado_sorteio.txt'), cab.join('\n') + '\n' + r.linhas.join('\n') + '\n');
  console.log(`firmware/main/pacote_teste.h (${(r.pacote.length / 1024).toFixed(0)} KB)`);
  console.log(`firmware/testes/pc/dourado_sorteio.txt: ${r.linhas.length} bichinhos, níveis ${JSON.stringify(niveis)}`);
} finally {
  await browser.close();
  srv.close();
}
