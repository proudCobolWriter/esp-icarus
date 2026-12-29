import { charts, data } from "./src/graphs.js";
import uiInit from "./src/ui.js";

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
	chartInstances.forEach((chart) => {
		chart.data.datasets.forEach((ds) => {
			const value = ds.data.at(-1) + (Math.random() * 2 - 1) * 20;

			ds.data.push(Math.min(Math.max(value, 0), 100));
			ds.data.shift();
		});

		chart.update();
	});
}, 100);

uiInit();
