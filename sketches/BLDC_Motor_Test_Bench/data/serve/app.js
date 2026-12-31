import { charts, data } from "/src/graphs.js";
import {
	CANVAS_WINDOW_HISTORY,
	CANVAS_WINDOW_STEP,
	roundToNthDecimal,
	countDecimals,
} from "/src/utils.js";
import uiInit from "/src/ui.js";

import Socket from "/src/socket.js";

const ws = new Socket("192.168.1.190");

const CANVAS_WINDOW_STEP_DEC = countDecimals(CANVAS_WINDOW_STEP);

const chartsMap = {
	["thrust-vs-throttle-chart"]: null,
	["energy-chart"]: null,
	["infrared-chart"]: null,
	["temperature-chart"]: null,
};

const k = Object.keys(chartsMap);
for (let i = 0; i < k.length; i++) {
	const canvasId = k[i];
	const [c, d] = [charts[i], data[i]];

	const canvas = document.getElementById(canvasId);
	if (!canvas) continue;

	const instance = new Chart(canvas, { ...c, data: d });
	chartsMap[k[i]] = instance;
}

const t0 = performance.now();
const addXYPoint = (chart, dataset, y) => {
	const elapsed = (performance.now() - t0) / 1000;

	for (const ds of chart.data.datasets) {
		if (!ds.label.startsWith(dataset)) continue;

		ds.data.push({ x: elapsed, y });

		const cutoff = elapsed - CANVAS_WINDOW_HISTORY * 1.1;
		while (ds.data.length > 2 && ds.data[1].x < cutoff) ds.data.shift();
	}

	chart.options.scales.x.min = roundToNthDecimal(
		elapsed - CANVAS_WINDOW_HISTORY,
		CANVAS_WINDOW_STEP_DEC,
	);

	chart.options.scales.x.max = roundToNthDecimal(
		elapsed,
		CANVAS_WINDOW_STEP_DEC,
	);

	chart.update();
};

// setInterval(() => {
// 	const elapsed = (performance.now() - t0) / 1000;
//
// 	for (const chart of chartInstances) {
// 		for (const ds of chart.data.datasets) {
// 			const prevY = ds.data.at(-1)?.y ?? 0;
// 			const nextY = Math.min(
// 				Math.max(prevY + (Math.random() * 2 - 1) * 12, 0),
// 				100,
// 			);
//
// 			ds.data.push({ x: elapsed, y: nextY });
//
// 			const cutoff = elapsed - CANVAS_WINDOW_HISTORY * 1.1;
// 			while (ds.data.length > 2 && ds.data[1].x < cutoff) ds.data.shift();
// 		}
//
// 		chart.options.scales.x.min = roundToNthDecimal(
// 			elapsed - CANVAS_WINDOW_HISTORY,
// 			CANVAS_WINDOW_STEP_DEC,
// 		);
//
// 		chart.options.scales.x.max = roundToNthDecimal(
// 			elapsed,
// 			CANVAS_WINDOW_STEP_DEC,
// 		);
//
// 		chart.update();
// 	}
// }, CANVAS_WINDOW_STEP * 1000);

uiInit(ws);

ws.callback = (_, payload) => {
	const telemetry = payload.telemetry;

	addXYPoint(chartsMap["thrust-vs-throttle-chart"], "Thrust", telemetry.mass);
	addXYPoint(
		chartsMap["thrust-vs-throttle-chart"],
		"Throttle",
		telemetry.throttle,
	);

	addXYPoint(chartsMap["energy-chart"], "Voltage", telemetry.voltage);
	addXYPoint(
		chartsMap["energy-chart"],
		"Cell Voltage",
		telemetry.cellVoltage,
	);
	addXYPoint(chartsMap["energy-chart"], "Current", telemetry.current);
	addXYPoint(chartsMap["energy-chart"], "Power", telemetry.power);
	addXYPoint(chartsMap["energy-chart"], "Efficiency", telemetry.efficiency);

	addXYPoint(chartsMap["infrared-chart"], "True Rotor RPM", telemetry.rpm);
	addXYPoint(
		chartsMap["infrared-chart"],
		"Windings Temperature",
		telemetry.temp,
	);
};
