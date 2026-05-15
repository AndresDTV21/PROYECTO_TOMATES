import { initializeApp } from "https://www.gstatic.com/firebasejs/10.12.2/firebase-app.js";

import {
    getDatabase,
    ref,
    onValue
} from "https://www.gstatic.com/firebasejs/10.12.2/firebase-database.js";

// ======================
// FIREBASE CONFIG
// ======================

const firebaseConfig = {

    databaseURL: "https://proyectotomates-a9525-default-rtdb.firebaseio.com/"
};

// ======================
// INIT FIREBASE
// ======================

const app = initializeApp(firebaseConfig);

const db = getDatabase(app);

// ======================
// HTML ELEMENTS
// ======================

const temperaturaHTML = document.getElementById("temperatura");
const humedadHTML = document.getElementById("humedad");

const ventiladorEstado = document.getElementById("ventiladorEstado");
const riegoEstado = document.getElementById("riegoEstado");

const ventiladorBox = document.getElementById("ventiladorBox");
const riegoBox = document.getElementById("riegoBox");

// ======================
// GRAFICA
// ======================

const ctx = document.getElementById("grafica");

const labels = [];
const datosTemperatura = [];
const datosHumedad = [];

const grafica = new Chart(ctx, {

    type: 'line',

    data: {

        labels: labels,

        datasets: [
            {
                label: 'Temperatura',
                data: datosTemperatura
            },
            {
                label: 'Humedad',
                data: datosHumedad
            }
        ]
    }
});

// ======================
// DATOS ACTUALES
// ======================

const actualRef = ref(db, "actual");

onValue(actualRef, (snapshot) => {

    const data = snapshot.val();

    temperaturaHTML.innerText = data.temperatura + " °C";
    humedadHTML.innerText = data.humedad + " %";

    // ======================
    // VENTILADOR
    // ======================

    if (data.ventilador) {

        ventiladorEstado.innerText = "ON";
        ventiladorBox.style.background = "#b91c1c";

    } else {

        ventiladorEstado.innerText = "OFF";
        ventiladorBox.style.background = "#166534";
    }

    // ======================
    // RIEGO
    // ======================

    if (data.riego) {

        riegoEstado.innerText = "ON";
        riegoBox.style.background = "#1d4ed8";

    } else {

        riegoEstado.innerText = "OFF";
        riegoBox.style.background = "#166534";
    }
});

// ======================
// HISTORICO
// ======================

const historicoRef = ref(db, "historico");

onValue(historicoRef, (snapshot) => {

    const data = snapshot.val();

    labels.length = 0;
    datosTemperatura.length = 0;
    datosHumedad.length = 0;

    for (const key in data) {

        labels.push(key.substring(0, 6));

        datosTemperatura.push(data[key].temperatura);

        datosHumedad.push(data[key].humedad);
    }

    grafica.update();
});