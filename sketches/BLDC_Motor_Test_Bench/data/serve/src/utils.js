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
