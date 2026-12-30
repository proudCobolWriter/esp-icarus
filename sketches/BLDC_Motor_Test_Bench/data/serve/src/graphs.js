import {
	constructLabels,
	CANVAS_WINDOW_HISTORY,
	CANVAS_WINDOW_STEP,
} from "./utils.js";

const INITIAL_DATA = constructLabels(
	CANVAS_WINDOW_HISTORY / CANVAS_WINDOW_STEP,
);

const charts = [
	{
		type: "line",
		data: null,
		options: {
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
					min: 0,
					max: 60,
					reverse: false,
					ticks: {
						stepSize: 10,
					},
				},
				y: {
					min: 0,
					max: 100,
				},
			},
		},
	},
	{
		type: "line",
		data: null,
		options: {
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
					min: 0,
					max: 60,
					reverse: false,
					ticks: {
						stepSize: 10,
					},
				},
				y: {
					min: 0,
					max: 100,
				},
			},
		},
	},
	{
		type: "line",
		data: null,
		options: {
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
					min: 0,
					max: 60,
					reverse: false,
					ticks: {
						stepSize: 10,
					},
				},
				y: {
					min: 0,
					max: 100,
				},
			},
		},
	},
	{
		type: "line",
		data: null,
		options: {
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
					min: 0,
					max: 60,
					reverse: false,
					ticks: {
						stepSize: 10,
					},
				},
				y: {
					min: 0,
					max: 100,
				},
			},
		},
	},
];

const data = [
	{
		datasets: [
			{
				label: "Thrust (g)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(0, 157, 255)",
				tension: 0.25,
			},
			{
				label: "Throttle (%)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(0, 0, 0)",
				tension: 0.25,
			},
		],
	},
	{
		datasets: [
			{
				label: "Voltage (V)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(84, 84, 217)",
				tension: 0.25,
			},
			{
				label: "Current (A)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(255, 252, 50)",
				tension: 0.25,
			},
			{
				label: "Power (W)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(51, 30, 30)",
				tension: 0.25,
			},
			{
				label: "Efficiency (g/W)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(255, 0, 174)",
				tension: 0.25,
			},
		],
	},
	{
		datasets: [
			{
				label: "ESC PWM",
				data: INITIAL_DATA,
				fill: true,
				borderColor: "rgb(0, 0, 0)",
				stepped: true,
			},
			{
				label: "True Rotor RPM",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(0, 255, 30)",
				tension: 0.25,
			},
			{
				label: "Windings Temperature (°C)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(255, 136, 0)",
				tension: 0.25,
			},
		],
	},
	{
		datasets: [
			{
				label: "Acceleration (g)",
				data: INITIAL_DATA,
				fill: true,
				borderColor: "rgb(0, 0, 0)",
				tension: 0.25,
			},
			{
				label: "Air pressure (hPa)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(204, 0, 255)",
				tension: 0.25,
			},
			{
				label: "Air temperature (°C)",
				data: INITIAL_DATA,
				fill: false,
				borderColor: "rgb(184, 255, 51)",
				tension: 0.25,
			},
		],
	},
];

export { charts, data };
