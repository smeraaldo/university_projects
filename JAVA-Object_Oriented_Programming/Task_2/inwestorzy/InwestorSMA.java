package inwestorzy;

import elementy.Akcja;
import zlecenia.Zlecenie;

import java.util.LinkedHashMap;
import java.util.List;

import static main.Losowanie.losuj;

public class InwestorSMA extends Inwestor {
    public InwestorSMA(int pieniądze, LinkedHashMap<Akcja, Integer> akcja) {
        super(pieniądze, akcja);
    }

    @Override
    public Zlecenie podajDecyzję(List<Akcja> akcji, int nrAktTury) {
        this.numerAktTury = nrAktTury;

        // Losujemy indeks akcji (spółki) zlecenia.
        int losowaDlaAkcji = losuj(0, akcji.size() - 1);
        Akcja losowaAkcja = akcji.get(losowaDlaAkcji);

        Boolean typ = losowaAkcja.jakieByłoPrzecięcie();

        // Jeżeli aktualna tura < 10 lub wynik jakieByłoPrzecięcie() null, inwestor nie robi zlecenie.
        if (nrAktTury < 10 || typ == null) {
            return null;
        }

        // Jeżeli było przecięcie,
        return losujZlecenie(typ, losowaAkcja, this);
    }
}
