# Zrealizować punkt 6 tak, aby możliwe było wysłanie id leku na Twój serwer,
# który zwróci wynik w odpowiedzi (skorzystaj z fastapi i uvicorn;
# wystarczy zademonstrowanie przesłania danych metodą POST, przez Execute w dokumentacji).

from fastapi import FastAPI, HTTPException
from pydantic import BaseModel
import pandas as pd

app = FastAPI()

# Czytamy dane z pliku CSV.
data = pd.read_csv('data/df6_data.csv')

class DrugID(BaseModel):
    id: int

# Metoda POST.
@app.post("/get_pathways/")
async def get_pathways(drug_id: DrugID):
    # Formatujemy.
    formatted_id = f"DB{str(drug_id.id).zfill(5)}"
    
    # Wyszukiwanie liczby unikalnych szlaków dla danego ID leku.
    result = data[data['ID'] == formatted_id]
    
    if result.empty:
        raise HTTPException(status_code=404, detail=f"Drug ID not found: {formatted_id}")
    
    pathways_count = result['Pathway'].values[0]
    return {"Drug ID": drug_id.id, "Number of Pathways": pathways_count}

# Uruchomienie: uvicorn punkt15:app --reload