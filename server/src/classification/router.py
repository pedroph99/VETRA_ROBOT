"""Foto binária via HTTP; sem rótulo verdadeiro nem cenário na requisição."""

import warnings
from io import BytesIO
from urllib.error import URLError
from urllib.request import urlopen

from fastapi import APIRouter, HTTPException, Query, Request
from PIL import Image, UnidentifiedImageError
from starlette.concurrency import run_in_threadpool

from server.src.classification.model import ModelBusy
from server.src.classification.schemas import Prediction
from server.src.config import CAMERA_URL

router = APIRouter(prefix="/api/classification", tags=["classificação"])
MAX_BYTES = 5 * 1024 * 1024
MAX_PIXELS = 16_000_000


def decode_image(data):
    try:
        with warnings.catch_warnings():
            warnings.simplefilter("error", Image.DecompressionBombWarning)
            with Image.open(BytesIO(data)) as image:
                if image.format not in ("JPEG", "PNG"):
                    raise ValueError("Use JPEG ou PNG.")
                if image.width * image.height > MAX_PIXELS:
                    raise ValueError("Imagem excede 16 megapixels.")
                image.load()
                return image.convert("RGB")
    except (
        UnidentifiedImageError,
        OSError,
        ValueError,
        Image.DecompressionBombWarning,
        Image.DecompressionBombError,
    ) as exc:
        raise HTTPException(
            422, "Imagem inválida: envie JPEG/PNG com até 16 megapixels."
        ) from exc


@router.get("/health")
def health(request: Request):
    classifier = getattr(request.app.state, "classifier", None)
    return {
        "ready": classifier is not None,
        "mode": "YOLOv5s-cls" if classifier else "unavailable",
    }


@router.post(
    "/predict",
    response_model=Prediction,
    openapi_extra={
        "requestBody": {
            "required": True,
            "content": {
                "image/jpeg": {"schema": {"type": "string", "format": "binary"}},
                "image/png": {"schema": {"type": "string", "format": "binary"}},
            },
        }
    },
)
async def predict(request: Request, crop: str = Query(min_length=1, max_length=60)):
    classifier = ready_classifier(request, crop)
    if request.headers.get("content-type", "").split(";")[0].strip() not in (
        "image/jpeg",
        "image/png",
    ):
        raise HTTPException(
            415, "Envie o corpo binário com Content-Type image/jpeg ou image/png."
        )
    data = bytearray()
    async for chunk in request.stream():
        if len(data) + len(chunk) > MAX_BYTES:
            raise HTTPException(413, "Foto excede 5 MiB.")
        data.extend(chunk)
    return await classify(classifier, data, crop)


@router.post("/camera", response_model=Prediction)
async def camera(request: Request, crop: str = Query(min_length=1, max_length=60)):
    """Captura uma foto na ESP32-CAM (CAMERA_URL) e classifica."""
    classifier = ready_classifier(request, crop)
    data = await run_in_threadpool(fetch_camera)
    return await classify(classifier, data, crop)


def ready_classifier(request, crop):
    classifier = getattr(request.app.state, "classifier", None)
    if classifier is None:
        raise HTTPException(
            503, "Modelo indisponível; não há fallback para resultado simulado."
        )
    if crop not in classifier.knowledge.data["culturas"]:
        raise HTTPException(422, "Cultura não suportada nesta integração.")
    return classifier


def fetch_camera():
    try:
        with urlopen(CAMERA_URL, timeout=10) as response:
            data = response.read(MAX_BYTES + 1)
    except (URLError, OSError) as exc:
        raise HTTPException(502, f"Câmera indisponível em {CAMERA_URL}.") from exc
    if len(data) > MAX_BYTES:
        raise HTTPException(413, "Foto excede 5 MiB.")
    return data


async def classify(classifier, data, crop):
    image = await run_in_threadpool(decode_image, data)
    try:
        return await run_in_threadpool(classifier.analyze, image, crop)
    except ModelBusy as exc:
        raise HTTPException(503, str(exc), headers={"Retry-After": "1"}) from exc
    finally:
        image.close()
