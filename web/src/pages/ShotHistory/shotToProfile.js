// Turns the recorded targets of a manual shot into the fewest profile phases that still follow them

const MAX_PHASES = 12; // the shot log keeps 12 phase transitions
const MAX_BREAKPOINTS = 40;
const SLIP_SAMPLES = 4; // a finger slip of up to 1 s is dropped
const PHASE_COST = 3; // error (bar² · s) an extra phase has to remove
const MIN_GAIN = 0.3; // the least error another level of detail has to remove
const RAMP_COST = 0.05;
const EASE_COST = 0.2;
const FLOW_WEIGHT = 1.5; // the pad spans 12 bar and 8 ml/s
const LIMIT_WEIGHT = 0.3; // the limit matters less than the driven value
const MIN_RAMP = 1; // s, a shorter ramp becomes a jump
const MIN_EASED_RAMP = 2; // s
const PREINFUSION_PRESSURE = 4; // bar
const WEIGHT_HEADROOM = 15; // s the last phase may run longer to reach the weight

// Same curves as BrewProcess.h
const EASINGS = {
  linear: t => t,
  'ease-in': t => t * t,
  'ease-out': t => 1 - (1 - t) * (1 - t),
  'ease-in-out': t => (t < 0.5 ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t)),
};

const round = value => Math.round(value * 10) / 10;

function median(points, key, from, to) {
  const values = points
    .slice(from, to)
    .map(p => p[key])
    .sort((a, b) => a - b);
  return values[Math.floor(values.length / 2)];
}

// Targets while the shot ran, starting when the pad was first touched
function getTargetPoints(samples) {
  const running = samples.filter(s => !s.systemInfo?.extendedRecording);
  const first = running.findIndex(s => s.tp > 0 || s.tf > 0);
  if (first < 0) return [];
  const start = first > 0 ? running[first - 1].t : 0;
  const steady = (key, i) =>
    median(running, key, Math.max(first, i - SLIP_SAMPLES), i + SLIP_SAMPLES + 1);
  return [
    { time: 0, pressure: 0, flow: 0, recordedPressure: 0, recordedFlow: 0, measured: 0 },
    ...running.slice(first).map((s, i) => ({
      time: (s.t - start) / 1000,
      pressure: steady('tp', first + i),
      flow: Math.max(0, steady('tf', first + i)),
      recordedPressure: s.tp,
      recordedFlow: s.tf,
      measured: s.cp,
    })),
  ];
}

// Corners of the recorded curves (Ramer-Douglas-Peucker)
function findCorners(points, tolerance) {
  const corners = new Set([1, points.length - 1]);
  for (const [key, weight] of [
    ['pressure', 1],
    ['flow', FLOW_WEIGHT],
  ]) {
    const stack = [[1, points.length - 1]];
    while (stack.length) {
      const [from, to] = stack.pop();
      const a = points[from];
      const b = points[to];
      let worst = tolerance;
      let corner = -1;
      for (let i = from + 1; i < to; i++) {
        const line = a[key] + ((b[key] - a[key]) * (points[i].time - a.time)) / (b.time - a.time);
        const error = Math.abs(points[i][key] - line) * weight;
        if (error > worst) {
          worst = error;
          corner = i;
        }
      }
      if (corner < 0) continue;
      corners.add(corner);
      stack.push([from, corner], [corner, to]);
    }
  }
  return [...corners].sort((a, b) => a - b);
}

// Best phase for the points from..to-1: a jump or a ramp that ends at one of the corners, then a hold
function fitPhase(points, from, to, corners) {
  const start = points[from - 1];
  let best = { cost: Infinity };
  for (const reached of corners) {
    if (reached < from || reached >= to) continue;
    const pressure = median(points, 'pressure', reached, to);
    const flow = median(points, 'flow', reached, to);
    const driven = pressure > 0 ? 'pressure' : 'flow';
    const end = driven === 'pressure' ? pressure : flow;
    const ramp = points[reached].time - start.time;
    const types =
      reached === from ? ['instant'] : ramp < MIN_EASED_RAMP ? ['linear'] : Object.keys(EASINGS);
    for (const type of types) {
      let cost = type === 'instant' ? 0 : type === 'linear' ? RAMP_COST : EASE_COST;
      for (let i = from; i < to && cost < best.cost; i++) {
        const point = points[i];
        const progress = Math.min(1, (point.time - start.time) / ramp);
        const alpha = type === 'instant' ? 1 : EASINGS[type](progress);
        const value = start[driven] + (end - start[driven]) * alpha;
        const pressureError =
          (point.pressure - (driven === 'pressure' ? value : pressure)) *
          (driven === 'pressure' ? 1 : LIMIT_WEIGHT);
        const flowError =
          (point.flow - (driven === 'flow' ? value : flow)) *
          FLOW_WEIGHT *
          (driven === 'flow' ? 1 : LIMIT_WEIGHT);
        cost += (pressureError ** 2 + flowError ** 2) * (point.time - points[i - 1].time);
      }
      if (cost < best.cost) {
        best = { cost, from, to, type, ramp, driven, pressure, flow, startValue: start[driven] };
      }
    }
  }
  if (best.ramp < MIN_RAMP) best.type = 'instant';
  return best;
}

function detectPhases(points) {
  let tolerance = 0.1; // bar
  let corners = findCorners(points, tolerance);
  while (corners.length > MAX_BREAKPOINTS) {
    tolerance *= 1.1;
    corners = findCorners(points, tolerance);
  }
  const bounds = [...corners, points.length];
  const fits = bounds.map((to, b) =>
    bounds.slice(0, b).map(from => fitPhase(points, from, to, corners)),
  );

  // best[b]: the cheapest way to cover everything up to bounds[b] with `count` phases
  let best = bounds.map((_, b) => ({ cost: b ? Infinity : 0, phases: [] }));
  const levels = [];
  for (let count = 1; count <= Math.min(MAX_PHASES, bounds.length - 1); count++) {
    const previous = best;
    best = bounds.map((_, b) => {
      let cheapest = { cost: Infinity };
      for (let a = 0; a < b; a++) {
        const cost = previous[a].cost + fits[b][a].cost;
        if (cost < cheapest.cost) cheapest = { cost, phases: [...previous[a].phases, fits[b][a]] };
      }
      return cheapest;
    });
    levels.push(best.at(-1));
  }
  const total = level => level.cost + level.phases.length * PHASE_COST;
  const suggested = levels.reduce((a, b) => (total(b) < total(a) ? b : a));
  // More detail stops where another phase no longer changes much
  const useful = levels.findLastIndex((l, i) => i > 0 && levels[i - 1].cost - l.cost > MIN_GAIN);
  return {
    levels: levels.slice(0, Math.max(useful, levels.indexOf(suggested)) + 1),
    suggested: levels.indexOf(suggested),
  };
}

function phaseName(phase, preinfusion, duration) {
  if (phase.type !== 'instant' && phase.ramp > duration / 2) {
    return phase[phase.driven] > phase.startValue ? 'Ramp up' : 'Decline';
  }
  return preinfusion ? 'Preinfusion' : 'Hold';
}

function toProfile(shot, points, detected) {
  const pressurized = points.findIndex(p => p.measured >= PREINFUSION_PRESSURE);
  let start = 0;
  const phases = detected.map((phase, index) => {
    const last = index === detected.length - 1;
    // The editor takes whole seconds; rounding the end times keeps the error from adding up
    const end = Math.max(start + 1, Math.round(points[phase.to - 1].time));
    const duration = end - start;
    start = end;
    const pump = {
      target: phase.driven,
      pressure: round(phase.pressure),
      flow: round(phase.flow),
    };
    const paused = pump[pump.target] === 0;
    const jump = paused || phase.type === 'instant';
    const preinfusion = !last && pressurized >= phase.to;
    const weight = last && shot.volume > 0 ? round(shot.volume) : 0;
    return {
      name: paused ? 'Pause' : phaseName(phase, preinfusion, duration),
      phase: preinfusion ? 'preinfusion' : 'brew',
      valve: 1,
      duration: weight ? duration + WEIGHT_HEADROOM : duration,
      pump: paused ? 0 : pump,
      transition: {
        type: jump ? 'instant' : phase.type,
        duration: jump ? 0 : Math.min(round(phase.ramp), duration),
        adaptive: false,
        target: 'time',
      },
      targets: weight ? [{ type: 'volumetric', operator: 'gte', value: weight }] : [],
    };
  });

  return {
    type: 'pro',
    temperature: round(shot.samples[0].tt),
    phases,
  };
}

// One profile per level of detail, the suggested level and the recorded targets for the preview
export function shotToProfiles(shot) {
  const points = getTargetPoints(shot.samples);
  if (points.length < 3) return null;
  const { levels, suggested } = detectPhases(points);
  const curve = key => points.map(p => ({ x: p.time, y: p[key] }));
  return {
    profiles: levels.map(level => toProfile(shot, points, level.phases)),
    suggested,
    recorded: { pressure: curve('recordedPressure'), flow: curve('recordedFlow') },
  };
}
