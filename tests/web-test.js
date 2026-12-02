// Drive the WebAssembly engine in node the way the web page does
// (cr_load / cr_start / cr_step / cr_winner) and print what it prints.
// Built with the text display layer (screen_log.c), every frame is a line
// of text that can be compared with the Linux build's output.
//
// usage: node web-test.js <crobots-node.js> <clock seconds> <cycles per step>
//                         [battles] robot.r ...
//   clock seconds: what time() returns (the random seed comes from it)
//   battles: "x2" runs a second battle without recompiling

'use strict';
const fs = require('fs');
const path = require('path');

const args = process.argv.slice(2);
const modPath = args.shift();
const clock = Number(args.shift()) * 1000;
const step = Number(args.shift());
let battles = 1;
if (/^x\d+$/.test(args[0])) battles = Number(args.shift().slice(1));
const files = args;

Date.now = () => clock;		// frozen clock, like faketime -f

const createCrobots = require(path.resolve(modPath));

createCrobots().then((M) => {
  const names = [];
  let slot = 0;
  for (const f of files) {
    const name = path.basename(f);
    const pName = M.stringToNewUTF8(name);
    const pSrc = M.stringToNewUTF8(fs.readFileSync(f, 'latin1'));
    const r = M._cr_load(slot, pName, pSrc);
    M._free(pName);
    M._free(pSrc);
    if (r === 0) names[slot++] = name;
  }
  for (let b = 0; b < battles; b++) {
    M._cr_start();
    while (M._cr_step(step))
      ;
    const w = M._cr_winner();
    console.log(w >= 0 ? `And the winner is: (${w + 1}) ${names[w]}` : "It's a draw");
  }
});
