const dc = document.getElementById("dashboard-container");
const at = document.getElementById("alt-text");

let lastStatusData = null;
let currentRoute = null;

window.addEventListener("hashchange", handleClientSideRouting);
window.addEventListener("DOMContentLoaded", () =>
	handleClientSideRouting(true),
);

const earthImport = import("/src/earth.js?v=1");
const socketImport = import("/src/socket.js?v=1");
const logManagerImport = import("/src/logmanager.js?v=1");

const [Viewer, Socket, LogManager] = await Promise.all([
	earthImport,
	socketImport,
	logManagerImport,
]);

at.classList.add("hidden");

const ws = new Socket();
const lm = new LogManager();

lm.setupEvents();
lm.ws = ws;

String.prototype.capitalize = function () {
	if (!this) return "";
	return this.at(0).toUpperCase().concat(this.slice(1));
};

function generateFlightPath(flightData) {
	for (let i = 0; i < flightData.length; i++) {
		const dataPoint = flightData[i];

		const dateOfOverflight = new Date(dataPoint.epoch * 1000 || 0);
		const options = {
			weekday: "long",
			year: "numeric",
			month: "long",
			day: "numeric",
			hour: "numeric",
			minute: "numeric",
			second: "numeric",
		};

		Viewer.entities.add({
			description: `
				<p>
					<b>Location:</b> latitude ${dataPoint.longitude}, longitude ${dataPoint.latitude}, altitude ${dataPoint.height}m<br>
					<b>Epoch (UNIX time):</b> ${Math.floor(dateOfOverflight.getTime() / 1000)}<br>
					<b>Date:</b> ${dateOfOverflight.toLocaleDateString(undefined, options).capitalize()}
				</p>`,
			position: Cesium.Cartesian3.fromDegrees(
				dataPoint.longitude,
				dataPoint.latitude,
				dataPoint.height, // height above ellipsoid
			),
			point: {
				pixelSize: 10,
				color: Cesium.Color.fromRandom(),
				heightReference: Cesium.HeightReference.RELATIVE_TO_GROUND,
				// heightReference: Cesium.HeightReference.CLAMP_TO_GROUND,
			},
		});
	}
}

const UNITS = [
	["year", 60 * 60 * 24 * 365],
	["month", 60 * 60 * 24 * 30],
	["week", 60 * 60 * 24 * 7],
	["day", 60 * 60 * 24],
	["hour", 60 * 60],
	["minute", 60],
	["second", 1],
];

function timeAgo(date, locale = navigator.language) {
	const seconds = (date.getTime() - Date.now()) / 1000;
	const rtf = new Intl.RelativeTimeFormat(locale, { numeric: "auto" });

	for (const [unit, secs] of UNITS) {
		if (Math.abs(seconds) >= secs || unit === "second") {
			return rtf.format(Math.trunc(seconds / secs), unit);
		}
	}
}

function formatUptime(uptime, locale = navigator.language) {
	const diffSecs = Math.floor(uptime / 1000);

	const seconds = diffSecs % 60;
	const minutes = Math.floor(diffSecs / 60) % 60;
	const hours = Math.floor(diffSecs / 3600) % 24;

	const fmt = new Intl.DurationFormat(locale, {
		style: "narrow",
	});

	return fmt.format({ hours, minutes, seconds });
}

function updateStatusCard() {
	if (currentRoute !== "dashboard") return;

	const statusCardElement = document.getElementById("card-system-status");
	if (!statusCardElement) return;

	const statusContainer = statusCardElement
		.getElementsByClassName("ts-status-text-container")
		.item(0);
	if (!statusContainer) return;

	const [status, time, strength] = Array.from(statusContainer.children);

	switch (ws.statusCode) {
		case -1:
			status.textContent = "OFFLINE";
			status.classList.add("offline");
			status.classList.remove("waiting");
			status.classList.remove("online");
			break;
		case 0:
			status.textContent = "WAITING";
			status.classList.remove("offline");
			status.classList.add("waiting");
			status.classList.remove("online");
			break;
		case 1:
			status.textContent = "ONLINE";
			status.classList.remove("offline");
			status.classList.remove("waiting");
			status.classList.add("online");
			break;
	}

	if (!lastStatusData) return;

	time.textContent = timeAgo(new Date(ws.lastConnectionTimestamp));
	strength.textContent = `Signal strength: Poor • RSSI: ${lastStatusData.wifi.rssi} dBm`;

	const userPoolSize = statusCardElement.querySelector(".card-title a");
	if (!userPoolSize) return;

	userPoolSize.textContent = lastStatusData.clients.count;

	const userPoolList = statusCardElement.querySelector("#user-pool ul");
	if (!userPoolList) return;

	let userNodes = [];
	for (const user of lastStatusData.clients.pool) {
		const [ip, uptime] = user.split("|");
		const uptimeInt = parseInt(uptime);

		const userNode = document.createElement("li");
		userNode.textContent = `${ip} (${uptimeInt < 1000 ? "now" : formatUptime(uptime)})`;

		userNodes.push(userNode);
	}

	userPoolList.replaceChildren(...userNodes);
}

let initialGPSdataLoaded = false;
ws.callback = (type, obj) => {
	switch (type) {
		case "SENSORS-HISTORY":
			if (initialGPSdataLoaded) return;
			initialGPSdataLoaded = true;

			let flightData = [];

			console.log("Adding the initial chunk of geopoints");

			for (const point of obj.sensors.gps.pastPoints) {
				flightData.push({
					latitude: point.lat,
					longitude: point.lon,
					height: point.alt,
					epoch: point.epoch,
				});
			}

			generateFlightPath(flightData);

			break;
		case "SENSORS":
			console.log("Adding individual geopoint");

			generateFlightPath([
				{
					latitude: obj.sensors.gps.lat,
					longitude: obj.sensors.gps.lon,
					height: obj.sensors.gps.alt,
					epoch: obj.sensors.gps.epoch,
				},
			]);

			break;
		case "LOG":
			lm.log(obj);
			break;
		case "LOGS-HISTORY":
			lm.log(obj);
			break;
		case "STATUS":
			lastStatusData = obj;
			break;
		case "ESP":
			lm.log("ESP32 WOKE UP");
			ws.send("retrieveReadings");
			ws.send("retrieveAllLogs");
			break;
		default:
			console.warn(`Unknown payload type received "${type}"!`);
	}
};

function handleClientSideRouting(firstConnection = false) {
	let currentHash = window.location.hash;

	if (currentHash === "") {
		currentHash = "#dashboard";
		window.location.hash = currentHash;
	}

	if (currentHash === "#earth") currentHash = "#cesium";

	const targetViewId = currentHash.replace("#", "") + "-container";
	const targetViewElement = document.getElementById(targetViewId);

	if (targetViewElement) {
		if (firstConnection) {
			targetViewElement.classList.add("hidden");
			targetViewElement.style.setProperty(
				"transition",
				"opacity 1s ease-in-out",
			);

			let intervalId = setInterval(() => {
				if (!at.classList.contains("hidden")) return;

				targetViewElement.classList.remove("hidden");
				// targetViewElement.style.removeProperty("transition");

				clearInterval(intervalId);
			}, 1e2);
		}

		targetViewElement.classList.add("active-view");

		document.querySelectorAll(".spa-view").forEach((view) => {
			if (view.id === targetViewId) {
				if (view.classList.contains("active-view")) return;
				view.classList.add("active-view");
			} else {
				view.classList.remove("active-view");
			}
		});

		currentRoute = currentHash.substring(1);
		updateNavigationLinks(currentHash);
	} else {
		console.warn(`Route target ${targetViewId} not found!`);
	}
}

function updateNavigationLinks(activeHash) {
	if (activeHash === "#cesium") activeHash = "#earth";

	document.querySelectorAll("nav .nav-card").forEach((link) => {
		const linkHash = link.getAttribute("href");

		if (
			linkHash === activeHash ||
			(linkHash === "#earth" && activeHash === "#dashboard")
		) {
			link.classList.add("active");
		} else {
			link.classList.remove("active");
		}
	});
}

setInterval(updateStatusCard, 500);
