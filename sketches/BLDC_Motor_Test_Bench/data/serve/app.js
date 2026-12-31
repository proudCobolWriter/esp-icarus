import { charts, data } from "/src/graphs.js";
import { CANVAS_WINDOW_HISTORY } from "/src/utils.js";
import uiInit from "/src/ui.js";

import Socket from "/src/socket.js";

const ws = new Socket("192.168.1.190");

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

const addXYPoint = (chart, dataset, x, y) => {
	for (const ds of chart.data.datasets) {
		if (!ds.label.startsWith(dataset)) continue;

		ds.data.push({ x, y });

		const cutoff = x - CANVAS_WINDOW_HISTORY * 1.1;
		while (ds.data.length > 2 && ds.data[1].x < cutoff) ds.data.shift();
	}
};

const updateCharts = (elapsed) => {
	for (const chart of Object.values(chartsMap)) {
		if (!chart) continue;

		chart.options.scales.x.min = elapsed - CANVAS_WINDOW_HISTORY;
		chart.options.scales.x.max = elapsed;
		chart.update();
	}
};

const generatePWMsignal = (telemetry) => {
	// fake signal, for the looks
	const chart = chartsMap["infrared-chart"];
	const datasets = chart.data.datasets;
	const ds = datasets.find((d) => d.label.startsWith("ESC PWM"));
	if (!ds) return;

	ds.data = [];

	const bound_min = chart.options.scales.x.min,
		bound_max = chart.options.scales.x.max;

	const idle = telemetry.pwm.idle,
		full = telemetry.pwm.full,
		frequency = telemetry.pwm.frequency;

	const throttle = telemetry.throttle;
	const dutyCycleUs = (throttle / 100.0) * (full - idle) + idle;
	const fullCycleUs = 1000000.0 / frequency;

	const teeth = 6; // how many PWM cycles visible
	const resolution = 256;
	const highValue = 0.75,
		lowValue = 0.25;

	for (
		let i = 0;
		i < CANVAS_WINDOW_HISTORY + 1;
		i += CANVAS_WINDOW_HISTORY / resolution
	) {
		const high =
			((i + 5) % (CANVAS_WINDOW_HISTORY / teeth)) / 20 >
			dutyCycleUs / fullCycleUs;

		ds.data.push({
			x: i + bound_min,
			y: high ? lowValue : highValue,
		});
	}
};

uiInit(ws);

ws.callback = (_, payload) => {
	const telemetry = payload.telemetry;
	const time = telemetry.timestamp / 1000.0;

	// Propulsion command & thrust

	addXYPoint(
		chartsMap["thrust-vs-throttle-chart"],
		"Thrust",
		time,
		telemetry.mass,
	);
	addXYPoint(
		chartsMap["thrust-vs-throttle-chart"],
		"Throttle",
		time,
		telemetry.throttle,
	);

	// Energy diagram

	addXYPoint(chartsMap["energy-chart"], "Voltage", time, telemetry.voltage);
	addXYPoint(
		chartsMap["energy-chart"],
		"Cell Voltage",
		time,
		telemetry.cellVoltage,
	);
	addXYPoint(chartsMap["energy-chart"], "Current", time, telemetry.current);
	addXYPoint(chartsMap["energy-chart"], "Power", time, telemetry.power);
	addXYPoint(
		chartsMap["energy-chart"],
		"Efficiency",
		time,
		telemetry.efficiency,
	);

	// Rotor & thermal telemetry diagram

	addXYPoint(
		chartsMap["infrared-chart"],
		"True Rotor RPM",
		time,
		telemetry.rpm,
	);
	addXYPoint(
		chartsMap["infrared-chart"],
		"Windings Temperature",
		time,
		telemetry.temp,
	);
	generatePWMsignal(telemetry);

	// Update all charts

	updateCharts(time);
};
