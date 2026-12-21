class LogManager {
	consoleContainer;
	streamUI;
	logs = [];

	constructor() {
		this.consoleContainer = document.getElementById("console-container");
		if (!this.consoleContainer) return;

		this.streamUI =
			this.consoleContainer.querySelector(".std-stream-output");
		if (!this.streamUI) return;
	}

	setupEvents() {
		const inputBox = document
			.getElementsByClassName("std-stream-input")
			.item(0);
		if (!inputBox) return;

		if (!("_handlers" in this)) {
			this._handlers = [];
		}

		this.removeEvents();

		const onInput = () => {
			if (inputBox.textContent !== "") return;

			inputBox.innerHTML = ""; // clears out eventual <br> tags
		};

		const onKeyDown = (event) => {
			if (event.key === "Enter") {
				if (inputBox.textContent === "") return;

				this.log(`$USER_COMMAND: ${inputBox.textContent}`);
				inputBox.innerHTML = "";
			}
		};

		inputBox.addEventListener("input", onInput);
		inputBox.addEventListener("keydown", onKeyDown);

		this._handlers.push([inputBox, "input", onInput]);
		this._handlers.push([inputBox, "keydown", onKeyDown]);
	}

	removeEvents() {
		if ("_handlers" in this) {
			this._handlers.forEach(([element, type, handler]) => {
				element.removeEventListener(type, handler);
			});
		}

		this._handlers = [];
	}

	addlines(messages) {
		if (!this.streamUI) return;

		const fragment = document.createDocumentFragment();

		for (let k = 0; k < messages.length; k++) {
			const message = messages[k];
			const paragraph = document.createElement("p");

			paragraph.classList.add("std-stream-line");
			paragraph.textContent = message;
			fragment.appendChild(paragraph);
		}

		this.streamUI.prepend(fragment);
	}

	log(message) {
		if (message === null) return;

		if (typeof message === "string") {
			this.logs.push(message);
			this.addlines([message]);
		} else if (
			typeof message === "object" &&
			!Array.isArray(message) &&
			Object.values(message).every((item) => typeof item === "string")
		) {
			this.logs.push(...message);
			this.addlines(message);
		}
	}

	latestlog() {
		return this.logs.at(-1);
	}

	flush() {
		this.logs = [];
	}
}

export function then(resolve) {
	resolve(LogManager);
}
