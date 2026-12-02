"use strict";
var Module = {
  washBenchmark: new URLSearchParams(location.search).get("benchmark") === "watercolor",
  benchmark: new URLSearchParams(location.search).has("benchmark"),
  canvas: document.getElementById("canvas"),
  onAbort(reason) { document.getElementById("progress").textContent = "The studio could not open. " + reason; }
};
