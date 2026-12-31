export const CANVAS_WINDOW_HISTORY = 60; // in secs
export const CANVAS_WINDOW_STEP_SIZE = 10;

export const point = {
	add: (chart, label, value) => {
		chart.data.labels.push(label);
		chart.data.datasets.forEach((ds) => ds.data.push(value));
		chart.update();
	},

	remove: (chart) => {
		chart.data.labels.pop();
		chart.data.datasets.forEach((ds) => ds.data.pop());
		chart.update();
	},
};

export function range(start, end, step = 1) {
	const arr = [];

	if (step == 0) return arr;

	for (let i = start; step > 0 ? i < end : i > end; i += step) {
		arr.push(i);
	}

	return arr;
}

export function constructLabels(n) {
	Array.from({ length: n }, (_, i) => ({
		x: -(CANVAS_WINDOW_HISTORY - i * 1),
		y: 0,
	}));
}

export function formatTimeScale(value) {
	return `T${value < 0 ? "-" : "+"}${Math.abs(Math.round(value))}s`;
}

export function roundToNthDecimal(num, n) {
	const factor = Math.pow(10, n);
	return Math.round((num + Number.EPSILON) * factor) / factor;
}

export function countDecimals(num) {
	const parts = num.toString().split(".");
	return parts[1] ? parts[1].length : 0;
}

export function shallowCopy(array) {
	return array?.map((element) => ({ ...element }));
}
