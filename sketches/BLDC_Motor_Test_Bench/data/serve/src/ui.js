import { roundToNthDecimal } from "/src/utils.js";

function main(ws, csv) {
	const throttleform = document.querySelector("form:has(#input-throttle)");
	const throttleinputbox = throttleform.firstElementChild;

	const isNumerical = (str) => /^\d+$/.test(str);

	let program = false;

	const throttleChange = () => {
		if (throttleinputbox.value === "") return;

		const num = parseInt(throttleinputbox.value);

		console.log(`Throttle is now set to ${num}%`);
		console.log(`Program is ${program ? "ON" : "OFF"}`);

		ws.send("SET-THROTTLE", program ? -1 : num);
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

			program = false;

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

			program = true;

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
}

export default main;
