export function grindAvailable(settings, capabilities) {
  return (
    !!settings?.smartGrindActive ||
    (!capabilities?.dualBoiler && Number(settings?.altRelayFunction ?? 1) === 1)
  );
}

// The grind tab also shows while a grinder that weighs on its own (jaapp-gbw) is connected.
export function grindTabAvailable(settings, capabilities, grindByWeight) {
  return grindAvailable(settings, capabilities) || !!grindByWeight;
}

// Weight mode on the grind card: a grind-by-weight grinder or a scale; never driven by the brew-by-weight flag.
export function grindWeightEnabled(grindWeightAvailable, grindTarget) {
  return !!grindWeightAvailable && Number(grindTarget) === 1;
}
