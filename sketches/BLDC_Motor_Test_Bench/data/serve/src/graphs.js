import {
	CANVAS_WINDOW_HISTORY,
	CANVAS_WINDOW_STEP_SIZE,
	constructLabels,
	formatTimeScale,
	shallowCopy,
} from "./utils.js";

const INITIAL_DATA = constructLabels(CANVAS_WINDOW_HISTORY);

const charts = [
	{
		type: "line",
		data: null,
		options: {
			responsive: true,
			maintainAspectRatio: false,
			animation: true,
			parsing: false,
			normalized: true,
			plugins: {
				title: {
					display: true,
					text: "Propulsion command & thrust",
					font: {
						size: 18,
					},
				},
				legend: {
					position: "bottom",
				},
			},
			animations: {
				x: { duration: 200 },
				y: { duration: 0 },
			},
			scales: {
				x: {
					type: "linear",
					bounds: "ticks",
					min: -CANVAS_WINDOW_HISTORY,
					max: 0,
					title: {
						display: false,
						text: "Time (s)",
					},
					ticks: {
						stepSize: CANVAS_WINDOW_STEP_SIZE,
						callback: formatTimeScale,
					},
				},
				y: {
					min: 0,
					max: 1000,
					title: {
						display: true,
						text: "Thrust (g)",
					},
				},
				percent: {
					type: "linear",
					min: 0,
					max: 100,
					position: "right",
					title: {
						display: true,
						text: "Throttle (%)",
					},
				},
			},
		},
	},
	{
		type: "line",
		data: null,
		options: {
			responsive: true,
			maintainAspectRatio: false,
			animation: true,
			parsing: false,
			normalized: true,
			plugins: {
				title: {
					display: true,
					text: "Energy diagram",
					font: {
						size: 18,
					},
				},
				legend: {
					position: "bottom",
				},
			},
			animations: {
				x: { duration: 200 },
				y: { duration: 0 },
			},
			scales: {
				x: {
					type: "linear",
					bounds: "ticks",
					min: -CANVAS_WINDOW_HISTORY,
					max: 0,
					title: {
						display: false,
						text: "Time (s)",
					},
					ticks: {
						stepSize: CANVAS_WINDOW_STEP_SIZE,
						callback: formatTimeScale,
					},
				},
				voltage: {
					type: "linear",
					min: 0,
					max: 12,
					position: "left",
					title: {
						display: true,
						text: "Voltage (V)",
					},
				},
				current: {
					type: "linear",
					min: 0,
					max: 20,
					position: "right",
					title: {
						display: true,
						text: "Current (A)",
					},
				},
				power: {
					type: "linear",
					min: 0,
					max: 100,
					position: "left",
					title: {
						display: true,
						text: "Power (W)",
					},
				},
				efficiency: {
					type: "linear",
					min: 0,
					max: 10,
					position: "right",
					title: {
						display: true,
						text: "Efficiency (g/W)",
					},
				},
			},
		},
	},
	{
		type: "line",
		data: null,
		options: {
			responsive: true,
			maintainAspectRatio: false,
			animation: true,
			parsing: false,
			normalized: true,
			plugins: {
				title: {
					display: true,
					text: "Rotor & thermal telemetry",
					font: {
						size: 18,
					},
				},
				legend: {
					position: "bottom",
				},
			},
			animations: {
				x: { duration: 200 },
				y: { duration: 0 },
			},
			scales: {
				x: {
					type: "linear",
					bounds: "ticks",
					min: -CANVAS_WINDOW_HISTORY,
					max: 0,
					title: {
						display: false,
						text: "Time (s)",
					},
					ticks: {
						stepSize: CANVAS_WINDOW_STEP_SIZE,
						callback: formatTimeScale,
					},
				},
				pwm: {
					type: "linear",
					min: 0,
					max: 1,
					position: "left",
					title: {
						display: false,
						text: "",
					},
					display: false,
				},
				rpm: {
					type: "linear",
					min: 0,
					// max: 100,
					position: "right",
					title: {
						display: true,
						text: "rotation/min",
					},
				},
				temp: {
					type: "linear",
					min: 0,
					//max: 50,
					position: "left",
					title: {
						display: true,
						text: "°C",
					},
				},
			},
		},
	},
	{
		type: "line",
		data: null,
		options: {
			responsive: true,
			maintainAspectRatio: false,
			animation: true,
			parsing: false,
			normalized: true,
			plugins: {
				title: {
					display: true,
					text: "Vibration & environment variables diagram",
					font: {
						size: 18,
					},
				},
				legend: {
					position: "bottom",
				},
			},
			animations: {
				x: { duration: 200 },
				y: { duration: 0 },
			},
			scales: {
				x: {
					type: "linear",
					bounds: "ticks",
					min: -CANVAS_WINDOW_HISTORY,
					max: 0,
					title: {
						display: false,
						text: "Time (s)",
					},
					ticks: {
						stepSize: CANVAS_WINDOW_STEP_SIZE,
						callback: formatTimeScale,
					},
				},
				accel: {
					type: "linear",
					min: 0.95,
					max: 1.05,
					position: "left",
					title: {
						display: true,
						text: "g",
					},
					display: false,
				},
				pressure: {
					type: "linear",
					min: 960,
					max: 1040,
					position: "right",
					title: {
						display: true,
						text: "hPa",
					},
				},
				outside_temp: {
					type: "linear",
					min: 0,
					max: 40,
					position: "left",
					title: {
						display: true,
						text: "°C",
					},
				},
			},
		},
	},
];

const data = [
	{
		datasets: [
			{
				label: "Thrust",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(0, 157, 255)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "y",
			},
			{
				label: "Throttle",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(255, 136, 0)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "percent",
			},
		],
	},
	{
		datasets: [
			{
				label: "Voltage",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(84, 84, 217)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "voltage",
			},
			{
				label: "Cell Voltage",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(29, 200, 230)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "voltage",
			},
			{
				label: "Current",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(255, 252, 50)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "current",
			},
			{
				label: "Power",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(51, 30, 30)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "power",
			},
			{
				label: "Efficiency",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(255, 0, 174)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "efficiency",
			},
		],
	},
	{
		datasets: [
			{
				label: "ESC PWM",
				data: shallowCopy(INITIAL_DATA),
				fill: true,
				borderColor: "rgb(0, 0, 0)",
				borderWidth: 2,
				pointRadius: 0,
				stepped: true,
				yAxisID: "pwm",
			},
			{
				label: "True Rotor RPM",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(0, 255, 30)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "rpm",
			},
			{
				label: "Windings Temperature",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(255, 136, 0)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "temp",
			},
		],
	},
	{
		datasets: [
			{
				label: "Acceleration",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(0, 0, 0)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "accel",
			},
			{
				label: "Air pressure",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(204, 0, 255)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "pressure",
			},
			{
				label: "Air temperature",
				data: shallowCopy(INITIAL_DATA),
				fill: false,
				borderColor: "rgb(184, 255, 51)",
				borderWidth: 2,
				pointRadius: 0,
				tension: 0.25,
				yAxisID: "outside_temp",
			},
		],
	},
];

export { charts, data };
