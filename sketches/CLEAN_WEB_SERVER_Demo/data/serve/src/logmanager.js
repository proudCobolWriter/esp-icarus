const mod = (n, m) => ((n % m) + m) % m;

class LogManager {
	// UI elements
	consoleContainer;
	streamUI;

	// Command history state machine
	historyPosition = 0;
	historyMode = false;
	sentCommands = [];

	// Logs history and websocket handler
	logs = [];
	ws = null;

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
			const key = event.key;

			if (key === "Enter") {
				const command = inputBox.textContent;
				if (command === "") return;

				this.log(`$USER_COMMAND_SENT: ${command}`);
				inputBox.innerHTML = "";

				this.historyMode = false;
				this.sentCommands.push(command);

				if (this.streamUI) this.streamUI.scrollTop = 0;
				if (this.ws) this.ws.send(command);
			} else if (key === "ArrowUp" || key === "ArrowDown") {
				if (this.sentCommands.length === 0) return;

				const delta = key === "ArrowUp" ? -1 : 1;

				if (!this.historyMode) {
					this.historyMode = true;
					this.historyPosition = this.sentCommands.length - 1;
				} else {
					this.historyPosition = mod(
						this.historyPosition + delta,
						this.sentCommands.length,
					);
				}

				inputBox.textContent = this.sentCommands[this.historyPosition];

				console.log(
					`Command line history position ${this.historyPosition} out of ${this.sentCommands.length - 1}`,
				);
			} else {
				this.historyMode = false;

				if (key === "Escape") {
					inputBox.innerHTML = "";
				}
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

	addLines(messages) {
		if (!this.streamUI) return;

		const fragment = document.createDocumentFragment();

		for (let k = 0; k < messages.length; k++) {
			const message = messages[k];
			const paragraph = document.createElement("p");

			paragraph.classList.add("std-stream-line");
			paragraph.textContent = message;

			fragment.prepend(paragraph);
		}

		this.streamUI.prepend(fragment);
	}

	reorderLines() {
		if (!this.streamUI) return;

		[...this.streamUI.children]
			.sort((a, b) => {
				const dateStringA = a.textContent
					.substring(1, 20)
					.replace(" ", "T");

				const dateStringB = b.textContent
					.substring(1, 20)
					.replace(" ", "T");

				const dateA = new Date(dateStringA),
					dateB = new Date(dateStringB);

				return dateA - dateB;
			})
			.forEach((node) => this.streamUI.appendChild(node));
	}

	log(message) {
		if (message === null) return;

		if (typeof message === "string") {
			this.logs.push(message);
			this.addLines([message]);
		} else if (
			Array.isArray(message) &&
			message.every((item) => typeof item === "string")
		) {
			this.logs.push(...message);
			this.addLines(message);
		}
	}

	latestLog() {
		return this.logs.at(-1);
	}

	flush() {
		this.logs = [];
	}
}

export function then(resolve) {
	resolve(LogManager);
}
