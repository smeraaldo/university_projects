package Main.Interfejsy;

import Zdarzenia.Zdarzenie;

public interface Kolejki {
    boolean czyKolejkaJestPełna();

    // Zwiększenie rozmiaru tablicy zdarzeń dwukrotnie.
    void zwiększRozmiarKolejki();

    // Dodawanie zdarzenia do kolejki.
    void dodajZdDoKolejki(Zdarzenie zdarzenie);

    void wypełnijKolejkę();

    void uruchomKolejkę();
}
