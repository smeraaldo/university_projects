package main;

import elementy.Akcja;
import elementy.ArkuszZleceń;
import inwestorzy.Inwestor;
import zlecenia.Zlecenie;

import java.util.Collections;
import java.util.HashMap;
import java.util.List;

public class SystemTransakcyjny {
    private final List<Inwestor> inwestorzy;
    private final List<Akcja> akcji;
    private final HashMap<Akcja, ArkuszZleceń> arkuszyZleceń;   // Dla każdej akcji będzie swój arkusz zleceń.

    private int nrAktTury;
    private final int liczbaTur;

    public SystemTransakcyjny(List<Inwestor> inwestorzy, List<Akcja> akcji, int liczbaTur) {
        this.inwestorzy = inwestorzy;
        this.akcji = akcji;

        // Robimy wszystkie arkuszy zleceń.
        HashMap<Akcja, ArkuszZleceń> ArkuszyZleceń = new HashMap<>();
        for (Akcja akcja : akcji) {
            ArkuszyZleceń.put(akcja, new ArkuszZleceń(akcja));
        }
        this.arkuszyZleceń = ArkuszyZleceń;

        this.liczbaTur = liczbaTur;
        nrAktTury = 0;
    }

    public void uruchom() {
        // Będziemy szli liczbaTur razy i odpytywać inwestorów o ich własne decyzje inwestycyjne,
        // a potem realizować ich zlecenia.
        while (nrAktTury < liczbaTur) {
            odpytajInwestorów();
            wykonajZlecenia();

            nrAktTury++;
        }

        wyświetlPortfeli();
    }

    private void wykonajZlecenia() {
        // Idziemy po wszystkich akcjach i uruchomiamy ich arkuszy zleceń.
        for (Akcja akcja : akcji) {
            arkuszyZleceń.get(akcja).uruchom(nrAktTury);
        }
    }

    private void odpytajInwestorów() {
        // Musimy odpytywać inwestorów w losowym dla każdej tury porządku.
        Collections.shuffle(inwestorzy);

        for (Inwestor inwestor : inwestorzy) {
            // Otrzymujemy zlecenie, a potem dodajemy go do odpowiedniego arkusza zleceń.
            Zlecenie zl = inwestor.podajDecyzję(akcji, nrAktTury);

            if (zl != null) {   // Jeżeli null, to inwestor nie złożył zlecenia.
                arkuszyZleceń.get(zl.getAkcja()).dodajZlecenie(zl);
            }
        }
    }

    private void wyświetlPortfeli() {
        for (Inwestor inw : inwestorzy) {
            System.out.println(inw);
        }
    }
}
