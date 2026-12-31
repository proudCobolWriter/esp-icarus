class CSVRecorder {
	_isRecording = false;

	_startTimestamp = 0; // UNIX
	_endTimestamp = 0; // UNIX

	_size = 0; // in kilobytes
	_buffer = "";

	callback = null;

	constructor() {}

	getRecordingLength() {
		if (!this._isRecording) {
			return (this._endTimestamp - this._startTimestamp) / 1000;
		} else {
			return (Date.now() - this._startTimestamp) / 1000;
		}
	}

	getRecordingSize() {
		return this._size;
	}

	startRecording() {
		if (this._isRecording == true) return;
		console.log("Recording was started!");

		this._startTimestamp = Date.now();
		this._endTimestamp = 0;
		this._size = 0;
		this._buffer = "";
		this.setHeaderVariables();
		this._isRecording = true;
	}

	endRecording() {
		if (this._isRecording == false) return;
		console.log("Recording was ended.");

		this._endTimestamp = Date.now();
		this._isRecording = false;
	}

	download() {
		const date = new Date().toISOString().replace(/:/g, "-");
		const fileName = `recording-${date}.csv`;

		const blob = new Blob([this._buffer], { type: "text/csv" });
		const url = URL.createObjectURL(blob);

		const a = document.createElement("a");
		a.href = url;
		a.download = fileName;

		document.body.append(a);

		a.click();
		a.remove();

		URL.revokeObjectURL(url); // free memory
	}

	setHeaderVariables() {
		if (this._buffer.split("\n").length > 1) return;

		this._buffer +=
			"time,throttle,thrust,voltage,cell_voltage,current,power,efficiency,rpm,temp\n";
	}

	logData(payload) {
		if (!this._isRecording) return;

		const telemetry = payload.telemetry;

		this._buffer += telemetry.timestamp / 1000;
		this._buffer += ",";
		this._buffer += telemetry.throttle;
		this._buffer += ",";
		this._buffer += telemetry.mass;
		this._buffer += ",";
		this._buffer += telemetry.voltage;
		this._buffer += ",";
		this._buffer += telemetry.cellVoltage;
		this._buffer += ",";
		this._buffer += telemetry.current;
		this._buffer += ",";
		this._buffer += telemetry.power;
		this._buffer += ",";
		this._buffer += telemetry.efficiency;
		this._buffer += ",";
		this._buffer += telemetry.rpm;
		this._buffer += ",";
		this._buffer += telemetry.temp;
		this._buffer += "\n";

		console.log("hello");

		const encoder = new TextEncoder();
		this._size = encoder.encode(this._buffer).length / 1024;

		this.callback?.();
	}
}

export default CSVRecorder;
