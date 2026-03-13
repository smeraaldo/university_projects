# Testy jednostkowe z pomocą biblioteki pytest dla punktu 15.

from fastapi.testclient import TestClient
from punkt15 import app

client = TestClient(app)

# Odpowiedź zawiera jedną ścieżkę.
def test_get_pathways_success_1():
    response = client.post("/get_pathways/", json={"id": 1})
    assert response.status_code == 200
    assert response.json() == {"Drug ID": 1, "Number of Pathways": 1}

# Odpowiedź zawiera zero ścieżek.
def test_get_pathways_success_0():
    response = client.post("/get_pathways/", json={"id": 4})
    assert response.status_code == 200
    assert response.json() == {"Drug ID": 4, "Number of Pathways": 0}

# Podane id nie istnieje.
def test_get_pathways_not_found():
    response = client.post("/get_pathways/", json={"id": 99999})
    assert response.status_code == 404
    assert response.json() == {"detail": "Drug ID not found: DB99999"}