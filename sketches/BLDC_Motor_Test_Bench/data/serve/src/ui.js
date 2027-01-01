import { roundToNthDecimal } from "/src/utils.js";

function main(ws, csv) {
	const throttleform = document.querySelector("form:has(#input-throttle)");
	const throttleinputbox = throttleform.firstElementChild;

	const isNumerical = (str) => /^\d+$/.test(str);

	let programRequested = false;

	const throttleChange = () => {
		if (throttleinputbox.value === "") return;

		const num = parseInt(throttleinputbox.value);

		console.log(`Throttle is now set to ${num}%`);
		console.log(`Program is ${programRequested ? "ON" : "OFF"}`);

		if (programRequested) {
			ws.send("SET-PROGRAM", "ON");
		} else {
			ws.send("SET-THROTTLE", num);
		}
	};

	throttleinputbox.value = 0; // default value

	throttleinputbox.addEventListener("beforeinput", (event) => {
		if (event.inputType === "insertText" && !isNumerical(event.data)) {
			event.preventDefault();
		}
	});

	throttleinputbox.addEventListener("input", () => {
		if (throttleinputbox.value === "") return;

		const num = parseInt(throttleinputbox.value);
		if (num < 0 || num > 100) {
			throttleinputbox.value = num > 100 ? 100 : 0;
		} else {
			throttleinputbox.value = num;
		}
	});

	throttleform.addEventListener("submit", (event) => {
		event.preventDefault();
		throttleChange();
	});

	const rampUpButton = document.getElementById("btn-ramp-up"),
		stopButton = document.getElementById("btn-stop"),
		programButton = document.getElementById("btn-run-program");

	let state = 0; // 0 for stopped, 1 for manual, 2 for program

	rampUpButton.onclick = () => {
		if (state === 0) {
			state = 1;

			rampUpButton.classList.remove("btn-active");
			stopButton.classList.add("btn-active");
			programButton.classList.remove("btn-active");

			throttleinputbox.classList.remove("input-inactive");
			throttleinputbox.disabled = false;
			throttleinputbox.value = 0;

			programRequested = false;

			throttleChange();
		}
	};

	stopButton.onclick = () => {
		if (state !== 0) {
			state = 0;

			rampUpButton.classList.add("btn-active");
			stopButton.classList.remove("btn-active");
			programButton.classList.add("btn-active");

			throttleinputbox.classList.add("input-inactive");
			throttleinputbox.disabled = true;
			throttleinputbox.value = 0;

			programRequested = false;

			throttleChange();
		}
	};

	programButton.onclick = () => {
		if (state === 0) {
			state = 2;

			rampUpButton.classList.remove("btn-active");
			stopButton.classList.add("btn-active");
			programButton.classList.remove("btn-active");

			throttleinputbox.classList.add("input-inactive");
			throttleinputbox.disabled = true;
			throttleinputbox.value = 0;

			programRequested = true;

			throttleChange();
		}
	};

	const startRecordingButton = document.getElementById("start-recording");
	const endRecordingButton = document.getElementById("end-recording");
	const downloadRecordingButton =
		document.getElementById("download-recording");

	const recordingLengthLabel = document.getElementById("recording-length");
	const recordingSizeLabel = document.getElementById("recording-size");

	let recordingButtonClicked = false;

	startRecordingButton.onclick = () => {
		if (recordingButtonClicked) return;

		startRecordingButton.classList.remove("btn-active");
		endRecordingButton.classList.add("btn-active");

		recordingButtonClicked = true;

		csv.startRecording();
	};

	endRecordingButton.onclick = () => {
		if (!recordingButtonClicked) return;

		startRecordingButton.classList.add("btn-active");
		endRecordingButton.classList.remove("btn-active");

		recordingButtonClicked = false;

		csv.endRecording();
	};

	downloadRecordingButton.onclick = () => {
		csv.download();
	};

	csv.callback = () => {
		recordingSizeLabel.textContent = `${roundToNthDecimal(csv.getRecordingSize(), 1)} KB`;
	};

	setInterval(() => {
		const length = csv.getRecordingLength();
		const seconds = Math.floor(length % 60),
			minutes = Math.floor(length / 60);

		recordingLengthLabel.textContent = `${minutes < 10 ? "0" + minutes : minutes}:${seconds < 10 ? "0" + seconds : seconds}`;
	}, 100);

	return [
		(isProgramRunning) => {
			state = isProgramRunning ? 2 : 0;

			if (isProgramRunning) {
				rampUpButton.classList.remove("btn-active");
				stopButton.classList.add("btn-active");
				programButton.classList.remove("btn-active");

				throttleinputbox.classList.add("input-inactive");
				throttleinputbox.disabled = true;
				throttleinputbox.value = 0;
			} else {
				rampUpButton.classList.add("btn-active");
				stopButton.classList.remove("btn-active");
				programButton.classList.add("btn-active");

				throttleinputbox.classList.remove("input-inactive");
				throttleinputbox.disabled = true;
				throttleinputbox.value = 0;
			}

			programRequested = isProgramRunning;
		},
		(state) => {
			const label = document.getElementById("arm-state-label");
			if (!label) return;

			label.innerHTML = `<u>${state}</u>`;

			if (state === "DISARMED") {
				label.classList.add("green-text");
				label.classList.remove("orange-text");
				label.classList.remove("red-text");
			} else if (state === "ARMING") {
				label.classList.remove("green-text");
				label.classList.add("orange-text");
				label.classList.remove("red-text");
			} else if (state === "ARMED") {
				label.classList.remove("green-text");
				label.classList.remove("orange-text");
				label.classList.add("red-text");
			}
		},
	];
}

export default main;
