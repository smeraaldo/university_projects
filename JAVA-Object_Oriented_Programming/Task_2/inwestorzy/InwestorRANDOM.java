package inwestorzy;

import elementy.Akcja;
import zlecenia.Zlecenie;

import java.util.LinkedHashMap;
import java.util.List;

import static main.Losowanie.losuj;

public class InwestorRANDOM extends Inwestor {
    public InwestorRANDOM(int gotówka, LinkedHashMap<Akcja, Integer> akcja) {
        super(gotówka, akcja);
    }

    @Override
    public Zlecenie podajDecyzję(List<Akcja> akcji, int numerAktTury) {
        this.numerAktTury = numerAktTury;

        // Losujemy typ (kupno/sprzedaż) zlecenia.
        int losowaDlaTypu = losuj(0, 1);
        boolean LosowyTyp = losowaDlaTypu == 0;

        // Losujemy indeks akcji (spółki) zlecenia.
        int losowaDlaAkcji = losuj(0, akcji.size() - 1);
        Akcja losowaAkcja = akcji.get(losowaDlaAkcji);

        return losujZlecenie(LosowyTyp, losowaAkcja, this);
    }
}
