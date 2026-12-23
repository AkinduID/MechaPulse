import json
import logging
import os
import pickle
import threading
from contextlib import asynccontextmanager
from datetime import datetime, timezone

import numpy as np
import pandas as pd
import paho.mqtt.client as mqtt
import uvicorn
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel, ValidationError

_model_path = os.path.join(
    os.path.dirname(__file__), "..", "trained_models",
    "machine_failure_detection_model3.pkl",
)
with open(_model_path, "rb") as model_file:
    model = pickle.load(model_file)

MQTT_HOST = os.getenv("MECHAPULSE_MQTT_HOST", "localhost")
MQTT_PORT = int(os.getenv("MECHAPULSE_MQTT_PORT", "1883"))
MQTT_USERNAME = os.getenv("MECHAPULSE_MQTT_USERNAME")
MQTT_PASSWORD = os.getenv("MECHAPULSE_MQTT_PASSWORD")
MQTT_FEATURES_TOPIC = os.getenv("MECHAPULSE_MQTT_FEATURES_TOPIC", "esp/test")
MQTT_PREDICTIONS_TOPIC = os.getenv(
    "MECHAPULSE_MQTT_PREDICTIONS_TOPIC", "esp/predictions"
)
FEATURE_COLUMNS = ["RMS", "Mean", "MA1", "MA2", "MA3", "F1", "F2", "F3"]

logging.basicConfig(level=logging.INFO)
logger = logging.getLogger("mechapulse.mqtt")
latest_prediction = None
prediction_lock = threading.Lock()


class Input(BaseModel):
    RMS: float
    Mean: float
    MA1: float
    MA2: float
    MA3: float
    F1: float
    F2: float
    F3: float


def _on_connect(client, userdata, flags, reason_code, properties):
    if reason_code.is_failure:
        logger.error("MQTT connection failed: %s", reason_code)
        return

    result, _ = client.subscribe(MQTT_FEATURES_TOPIC)
    if result != mqtt.MQTT_ERR_SUCCESS:
        logger.error("Could not subscribe to MQTT topic %s", MQTT_FEATURES_TOPIC)
        return
    logger.info("Subscribed to MQTT topic %s", MQTT_FEATURES_TOPIC)


def _on_message(client, userdata, message):
    global latest_prediction
    try:
        payload = json.loads(message.payload)
        if not isinstance(payload, dict):
            raise ValueError("message must be a JSON object")
        if payload.get("sensorType") != "MAX9814":
            raise ValueError("unexpected sensorType")
        features = Input(**payload["features"])
        feature_values = features.dict()
        if not np.isfinite(list(feature_values.values())).all():
            raise ValueError("features must all be finite numbers")
    except (UnicodeDecodeError, json.JSONDecodeError, KeyError, TypeError,
            ValueError, ValidationError) as error:
        logger.warning("Ignoring invalid MQTT audio message: %s", error)
        return

    try:
        feature_frame = pd.DataFrame([feature_values], columns=FEATURE_COLUMNS)
        prediction = int(model.predict(feature_frame)[0])
    except Exception:
        logger.exception("Model inference failed for MQTT audio message")
        return

    result = {
        "device": payload.get("device", "unknown"),
        "sensorType": payload["sensorType"],
        "sampleRate": payload.get("sampleRate"),
        "sampleCount": payload.get("sampleCount"),
        "features": feature_values,
        "prediction": prediction,
        "receivedAt": datetime.now(timezone.utc).isoformat(),
    }
    with prediction_lock:
        latest_prediction = result

    try:
        info = client.publish(MQTT_PREDICTIONS_TOPIC, json.dumps(result))
        if info.rc != mqtt.MQTT_ERR_SUCCESS:
            logger.error("Could not publish prediction to %s", MQTT_PREDICTIONS_TOPIC)
    except Exception:
        logger.exception("Could not publish prediction to %s", MQTT_PREDICTIONS_TOPIC)
    logger.info("Prediction for %s: %s", result["device"], prediction)


def _create_mqtt_client():
    client = mqtt.Client(
        mqtt.CallbackAPIVersion.VERSION2,
        client_id="MechaPulse-Backend",
    )
    if MQTT_USERNAME:
        client.username_pw_set(MQTT_USERNAME, MQTT_PASSWORD)
    client.on_connect = _on_connect
    client.on_message = _on_message
    return client


@asynccontextmanager
async def lifespan(app: FastAPI):
    client = _create_mqtt_client()
    client.connect_async(MQTT_HOST, MQTT_PORT, keepalive=60)
    client.loop_start()
    app.state.mqtt_client = client
    logger.info("Starting MQTT client for %s:%s", MQTT_HOST, MQTT_PORT)
    try:
        yield
    finally:
        client.disconnect()
        client.loop_stop()


app = FastAPI(lifespan=lifespan)


@app.get("/")
def read_root():
    return {
        "msg": "Machine Failure Predictor",
        "mqttFeaturesTopic": MQTT_FEATURES_TOPIC,
        "mqttPredictionsTopic": MQTT_PREDICTIONS_TOPIC,
    }


@app.post("/predict")
def predict_failure(input: Input):
    feature_frame = pd.DataFrame([input.dict()], columns=FEATURE_COLUMNS)
    prediction = int(model.predict(feature_frame)[0])
    return {"prediction": prediction}


@app.get("/latest-prediction")
def get_latest_prediction():
    with prediction_lock:
        if latest_prediction is None:
            raise HTTPException(status_code=404, detail="No MQTT prediction received yet")
        return latest_prediction


@app.post("/receive-request")
def receive_request():
    return {"status": "success", "message": "Request received successfully"}


if __name__ == "__main__":
    uvicorn.run(app, port=8000)
