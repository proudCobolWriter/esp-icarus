function addPoint(chart, label, value) {
	chart.data.labels.push(label);
	chart.data.datasets.forEach((ds) => ds.data.push(value));
	chart.update();
}

function removePoint(chart) {
	chart.data.labels.pop();
	chart.data.datasets.forEach((ds) => ds.data.pop());
	chart.update();
}

function range(start, end, step = 1) {
	const arr = [];

	if (step == 0) return arr;

	for (let i = start; step > 0 ? i < end : i > end; i += step) {
		arr.push(i);
	}

	return arr;
}

const BUFFER_SIZE = 60; // number of seconds to keep track of

const canvas1 = document.getElementById("thrust-vs-throttle-chart");
const canvas2 = document.getElementById("energy-chart");
const canvas3 = document.getElementById("infrared-chart");
const canvas4 = document.getElementById("temperature-chart");

const labels = range(BUFFER_SIZE, 0, -1);

const data1 = {
	labels,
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
};

const data2 = {
	labels,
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
};

const data3 = {
	labels,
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
};

const data4 = {
	labels,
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
};

const chart1 = new Chart(canvas1, {
	type: "line",
	data: data1,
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
});

const chart2 = new Chart(canvas2, {
	type: "line",
	data: data2,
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
});

const chart3 = new Chart(canvas3, {
	type: "line",
	data: data3,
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
});

const chart4 = new Chart(canvas4, {
	type: "line",
	data: data4,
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
});

setInterval(() => {
	[chart1, chart2, chart3, chart4].forEach((chart) => {
		chart.data.datasets.forEach((ds) => {
			const data = ds.data;
			const value = data.at(-1) + (Math.random() * 2 - 1) * 20;

			ds.data.push(Math.min(Math.max(value, 0), 100));
			ds.data.shift();
		});

		chart.update();
	});
}, 100);

const throttleform = document.querySelector("form:has(#input-throttle)");
const throttleinputbox = throttleform.firstElementChild;

const isNumerical = (str) => /^\d+$/.test(str);

const throttleChange = () => {
    if (throttleinputbox.value === "") return;

    const num = parseInt(throttleinputbox.value);

    console.log(`Throttle is now set to ${num}%`);
};

throttleinputbox.value = 0; // default value

throttleinputbox.addEventListener("beforeinput", (event) => {
    if (event.inputType === "insertText" && !isNumerical(event.data)) {
        event.preventDefault();
    }
})

throttleinputbox.addEventListener("input", () => {
    if (throttleinputbox.value === "") return;

    const num = parseInt(throttleinputbox.value);
    if (num < 0 || num > 100) {
        throttleinputbox.value = num > 100 ? 100 : 0;
    } else {
        throttleinputbox.value = num;
    }
})

throttleform.addEventListener("submit", (event) => {
    event.preventDefault();
    throttleChange();
})

const button1 = document.getElementById("btn-ramp-up"),
	button2 = document.getElementById("btn-stop"),
	button3 = document.getElementById("btn-run-program");

let state = 0; // 0 for stopped, 1 for manual, 2 for program

button1.onclick = () => {
	if (state === 0) {
		state = 1;

		button1.classList.remove("btn-active");
		button3.classList.remove("btn-active");
		button2.classList.add("btn-active");

        throttleinputbox.classList.remove("input-inactive");
        throttleinputbox.disabled = false;

        throttleChange();
	}
};

button2.onclick = () => {
	if (state !== 0) {
		state = 0;

		button1.classList.add("btn-active");
		button3.classList.add("btn-active");
		button2.classList.remove("btn-active");

        throttleinputbox.classList.add("input-inactive");
        throttleinputbox.disabled = true;
        throttleinputbox.value = 0;

        throttleChange();
	}
};

button3.onclick = () => {
	if (state === 0) {
		state = 2;

		button1.classList.remove("btn-active");
		button3.classList.remove("btn-active");
		button2.classList.add("btn-active");

        throttleinputbox.classList.add("input-inactive");
        throttleinputbox.disabled = true;
        throttleinputbox.value = 0;

        throttleChange();
	}
};