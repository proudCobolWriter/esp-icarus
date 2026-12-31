class Socket {
	static RETRY_RECONNECT_INTERVAL = 5;
	static MAX_RETRIES = 10;

	gateway = "";
	ws = null;
	callback = null;

	_retries = 0;
	_intentionalClose = false;

	constructor(ip = window.location.hostname) {
		this.gateway = `ws://${ip}/ws`;
		this.initWebSocket();
	}

	initWebSocket() {
		console.log("Attempting WebSocket connection...");

		this.ws = new WebSocket(this.gateway);
		this.ws.onopen = (event) => this.onOpen(event);
		this.ws.onclose = (event) => this.onClose(event);
		this.ws.onmessage = (event) => this.onMessage(event);
		this.ws.onerror = (err) => this.onError(err);
	}

	onOpen(event) {
		this._retries = 0;
		console.log("Connection opened successfully!");
	}

	onClose(event) {
		if (this._intentionalClose) return;
		if (this._retries > Socket.MAX_RETRIES) {
			console.error("Max connection attempts reached.");
			return;
		}

		const delay =
			Socket.RETRY_RECONNECT_INTERVAL * Math.pow(2, this._retries);
		this._retries++;

		console.log(
			`Connection closed, retrying connection in ${delay} seconds...`,
		);

		setTimeout(() => this.initWebSocket(), delay * 1000);
	}

	onError(err) {
		console.error("WebSocket error:", err);
	}

	onMessage(event) {
		const raw = event.data;

		try {
			const separatorIndex = raw.indexOf(":");
			const type = raw.slice(0, separatorIndex);
			const payload = raw.slice(separatorIndex + 1);

			if (type === "DATA") {
				const parsed = JSON.parse(payload);

				this.callback?.(type, parsed);
			}
		} catch (err) {
			console.error("Error parsing JSON packet:", err);
		}
	}

	close() {
		this._intentionalClose = true;
		this.ws?.close(1000, "User-requested disconnect");
	}

	send(command, payload) {
		if (!this.ws || this.ws.readyState !== WebSocket.OPEN) return;
		this.ws.send(command + ":" + payload);
	}
}

export default Socket;
