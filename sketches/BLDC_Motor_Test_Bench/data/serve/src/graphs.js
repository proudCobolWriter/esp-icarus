import { range } from "./utils.js";

const BUFFER_SIZE = 61; // number of seconds to keep track of
const LABELS = range(BUFFER_SIZE - 1, -1, -1);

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
					reverse: true,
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
					reverse: true,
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
					reverse: true,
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
					reverse: true,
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
		labels: LABELS,
		datasets: [
			{
				label: "Thrust (g)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(0, 157, 255)",
				tension: 0.25,
			},
			{
				label: "Throttle (%)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(0, 0, 0)",
				tension: 0.25,
			},
		],
	},
	{
		labels: LABELS,
		datasets: [
			{
				label: "Voltage (V)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(84, 84, 217)",
				tension: 0.25,
			},
			{
				label: "Current (A)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(255, 252, 50)",
				tension: 0.25,
			},
			{
				label: "Power (W)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(51, 30, 30)",
				tension: 0.25,
			},
			{
				label: "Efficiency (g/W)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(255, 0, 174)",
				tension: 0.25,
			},
		],
	},
	{
		labels: LABELS,
		datasets: [
			{
				label: "ESC PWM",
				data: Array(BUFFER_SIZE).fill(0),
				fill: true,
				borderColor: "rgb(0, 0, 0)",
				stepped: true,
			},
			{
				label: "True Rotor RPM",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(0, 255, 30)",
				tension: 0.25,
			},
			{
				label: "Windings Temperature (°C)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(255, 136, 0)",
				tension: 0.25,
			},
		],
	},
	{
		labels: LABELS,
		datasets: [
			{
				label: "Acceleration (g)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: true,
				borderColor: "rgb(0, 0, 0)",
				tension: 0.25,
			},
			{
				label: "Air pressure (hPa)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(204, 0, 255)",
				tension: 0.25,
			},
			{
				label: "Air temperature (°C)",
				data: Array(BUFFER_SIZE).fill(0),
				fill: false,
				borderColor: "rgb(184, 255, 51)",
				tension: 0.25,
			},
		],
	},
];

export { charts, data };
