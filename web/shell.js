"use strict";
var Module = {
  canvas: document.getElementById("canvas"),
  onAbort(reason) { document.getElementById("progress").textContent = "The studio could not open. " + reason; }
};
