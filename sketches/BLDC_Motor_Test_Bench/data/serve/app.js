import { charts, data } from "./src/graphs.js";
import { CANVAS_WINDOW_HISTORY, CANVAS_WINDOW_STEP } from "./src/utils.js";
import uiInit from "./src/ui.js";

const t0 = performance.now();

const canvases = [
	"thrust-vs-throttle-chart",
	"energy-chart",
	"infrared-chart",
	"temperature-chart",
];

let chartInstances = [];

for (let i = 0; i < charts.length; i++) {
	const canvasId = canvases[i];
	const [c, d] = [charts[i], data[i]];

	const canvas = document.getElementById(canvasId);
	if (!canvas) continue;

	const instance = new Chart(canvas, { ...c, data: d });
	chartInstances.push(instance);
}

setInterval(() => {
	const elapsed = (performance.now() - t0) / 1000;

	for (const chart of chartInstances) {
		for (const ds of chart.data.datasets) {
			const prevY = ds.data.at(-1)?.y ?? 0;
			const nextY = Math.min(
				Math.max(prevY + (Math.random() * 2 - 1) * 12, 0),
				100,
			);

			ds.data.push({ x: elapsed, y: nextY });

			const cutoff = elapsed - CANVAS_WINDOW_HISTORY;
			while (ds.data.length > 2 && ds.data[1].x < cutoff) ds.data.shift();
		}

		chart.options.scales.x.min = Math.round(
			elapsed - CANVAS_WINDOW_HISTORY,
		);

		chart.options.scales.x.max = Math.round(elapsed);

		chart.update();
	}
}, CANVAS_WINDOW_STEP * 1000);

uiInit();
