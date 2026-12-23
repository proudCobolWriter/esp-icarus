class Socket {
	// all in second(s)
	static TIMEOUT_LIMIT = 10; // the time after the last packet was received before we start pinging
	static PING_INTERVAL = 5;
	static MAX_PINGS = 3;
	static RETRY_RECONNECT_INTERVAL = 5;

	statusCode = -1; // -1 for offline, 0 for waiting, 1 for online

	lastConnectionTimestamp = null;
	lastHeartbeatTimestamp = Date.now();
	attempts = 0;

	interval = null;
	callback = null;

	constructor(ip = window.location.hostname) {
		//this.gateway = `ws://${ip}/ws`;
		this.gateway = `ws://${"192.168.1.190"}/ws`;
		this.initWebSocket();
	}

	send(cmd) {
		if (!this.ws || this.ws.readyState !== WebSocket.OPEN) return;
		this.ws.send(cmd);
	}

	initWebSocket() {
		console.log("Attempting WebSocket connection...");
		this.ws = new WebSocket(this.gateway);
		this.ws.onopen = (event) => this.onOpen(event);
		this.ws.onclose = (event) => this.onClose(event);
		this.ws.onmessage = (event) => this.onMessage(event);
	}

	onOpen(event) {
		console.log("Connection opened successfully!");

		console.log("Started the heartbeat monitor.");
		this.interval = setInterval(
			() => this.onInterval(),
			Socket.PING_INTERVAL * 1000,
		);

		this.statusCode = 1;
		this.lastConnectionTimestamp = Date.now();

		this.send("retrieveReadings");
		this.send("retrieveAllLogs");
	}

	onClose(event) {
		if (this.interval) {
			console.log("Closing the heartbeat monitor.");
			clearInterval(this.interval);
			this.interval = null;
		}

		console.log(
			`Connection closed, retrying connection in ${Socket.RETRY_RECONNECT_INTERVAL} seconds...`,
		);

		setTimeout(
			() => this.initWebSocket(),
			Socket.RETRY_RECONNECT_INTERVAL * 1000,
		);

		if (this.statusCode !== -1) {
			this.statusCode = -1;
			this.lastConnectionTimestamp = Date.now();
		}
	}

	onMessage(event) {
		const rawMessage = event.data;

		console.log("Data received:", rawMessage);

		this.lastHeartbeatTimestamp = Date.now();
		this.attempts = 0;

		try {
			let separatorIndex = rawMessage.indexOf(":");
			let type = rawMessage.slice(0, separatorIndex);
			let payload = rawMessage.slice(separatorIndex + 1);

			switch (type) {
				case "PING":
					this.send("PONG");
					return;
				case "PONG":
					console.log("Heartbeat confirmed.");
					return;
				case "ESP": // wake up call
					if (payload !== "ONLINE") return;
					console.log("ESP is (back) online!");
					break;
				case "LOG":
					// this case is only useful for blocking the default statement,
					// because the value expected is NOT a JSON object.
					break;
				default:
					payload = JSON.parse(payload || "{}");
			}

			if (!this.callback) return;
			this.callback(type, payload);
		} catch (err) {
			console.error("Error parsing telemetry JSON:", err);
		}
	}

	onInterval() {
		if (!this.interval) return;

		const now = Date.now();
		const secondsElapsed = (now - this.lastHeartbeatTimestamp) / 1000;

		if (secondsElapsed >= Socket.TIMEOUT_LIMIT) {
			if (this.attempts < Socket.MAX_PINGS) {
				console.log(
					`No data received for over ${Socket.TIMEOUT_LIMIT} seconds... Testing line with PING...`,
				);

				this.statusCode = 0;
				if (this.attempts === 0) this.lastConnectionTimestamp = now;

				this.send("PING");
				this.attempts += 1;

				return;
			}

			console.warn(
				"Max pings exceeded without response. Terminating connection...",
			);

			if (this.interval) {
				console.log("Closing the heartbeat monitor.");
				clearInterval(this.interval);
				this.interval = null;
			}

			this.ws.close();
			this.statusCode = -1;
			this.lastConnectionTimestamp = now;
		}
	}
}

export function then(resolve) {
	resolve(Socket);
}
