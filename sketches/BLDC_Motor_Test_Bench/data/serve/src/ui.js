function main(ws) {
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
}

export default main;
