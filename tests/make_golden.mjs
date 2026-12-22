// 원본 timecode.ts로 정답값을 만든다: node make_golden.mjs <timecode.ts 경로> > timecode_golden.txt
import { pathToFileURL } from 'node:url';
const { FPS_MODES, computeTc } = await import(pathToFileURL(process.argv[2]));
const times = [0, 1, 999, 1000, 59999, 60000, 60060, 60061, 599999, 600000, 600600, 3599999, 3600000, 43200000, 86399966, 86399967, 86399999];
for (let ms = 7; ms < 86400000; ms += 86413) times.push(ms);
for (let ms = 59900; ms < 60200; ms++) times.push(ms);
for (const ms of times)
  FPS_MODES.forEach((m, i) => {
    const t = computeTc(ms, m.fps, m.drop);
    console.log(ms, i, t.h, t.m, t.s, t.f);
  });
