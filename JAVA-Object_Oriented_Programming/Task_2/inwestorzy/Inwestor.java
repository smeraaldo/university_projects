package inwestorzy;

import elementy.Akcja;
import zlecenia.*;

import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;

import static main.Losowanie.losuj;

// Będę używał tutaj protected dla niektórych atrybutów i metod, bo chcę bezpośrednio używać je z innych inwestorów.
// Inwestorzy są w jednym pakiecie, więc nie będzie bezpośredniego sięgania do cudzych atrybutów.
public abstract class Inwestor {
    protected int gotówka;
    protected LinkedHashMap<Akcja, Integer> portfel;  // Portfel inwestora jako AKCJA:liczbaAkcji.
    protected int numerAktTury;

    public Inwestor(int gotówka, LinkedHashMap<Akcja, Integer> portfel) {
        this.gotówka = gotówka;

        this.portfel = new LinkedHashMap<>(portfel);
    }

    public abstract Zlecenie podajDecyzję(List<Akcja> akcji, int numerAktTury);

    public int getGotówka() {
        return gotówka;
    }

    public int getLiczbaAkcji(Akcja akcja) {
        return portfel.get(akcja);
    }

    public void setGotówka(int gotówka) {
        this.gotówka = gotówka;
    }

    public void setLiczbaAkcji(Akcja akcja, int liczbaAkcji) {
        portfel.put(akcja, liczbaAkcji);
    }

    protected Zlecenie losujZlecenie(boolean typ, Akcja akcja, Inwestor inw) {
        // Losujemy limit ceny zgodnie z ceną ostatniej transakcji +-10, żeby było jakieś losowanie.
        int losowyLimitCeny = losuj(akcja.getOstatniaCena() - 10, akcja.getOstatniaCena() + 10);

        // Jeżeli typ jest true, czyli to jest kupno, to mamy inne ograniczenie na liczbę akcji.
        int lLiczbaAkcji;
        if (typ) {
            // Losujemy liczbę akcji tak, aby inwestor miał gotówkę.
            if (gotówka < losowyLimitCeny || losowyLimitCeny < 1) {
                // Jeżeli inwestor nie ma gotówki dla chociaż jednej akcji, nie będzie robić zlecenie w tej turze.
                return null;
            }

            lLiczbaAkcji = losuj(1, gotówka / losowyLimitCeny);
        } else {
            // Jeżeli inwestor ma 0 sztuk losowej akcji, nie będzie robić zlecenie w tej turze.
            if (portfel.get(akcja) < 1) {
                return null;
            }

            // Losujemy liczbę akcji tak, aby inwestor miał akcji.
            lLiczbaAkcji = losuj(1, portfel.get(akcja));
        }

        // Losujemy termin ważności zlecenia.
        int losowaLiczba = losuj(0, 3);

        return switch (losowaLiczba) {
            case 0 -> new ZlecenieBezTerminu(typ, akcja, lLiczbaAkcji, losowyLimitCeny, inw);
            case 1 -> new ZlecenieDoKońcaOkrTury(typ, akcja, lLiczbaAkcji, losowyLimitCeny, inw, numerAktTury);
            case 2 -> new ZlecenieNatychmiastowe(typ, akcja, lLiczbaAkcji, losowyLimitCeny, inw);
            case 3 -> new ZlecenieWA(typ, akcja, lLiczbaAkcji, losowyLimitCeny, inw);

            default -> null;
        };
    }

    @Override
    public String toString() {
        // Wyświetlanie gotówki oraz portfelu inwestora.
        StringBuilder wszystkieAkcji = new StringBuilder();

        // Idziemy po portfelu inwestora i wyświetlamy go akcji.
        for (HashMap.Entry<Akcja, Integer> entry : portfel.entrySet()) {
            Akcja klucz = entry.getKey();
            Integer wartość = entry.getValue();
            wszystkieAkcji.append(" ").append(klucz).append(":").append(wartość);
        }

        return gotówka + wszystkieAkcji.toString();
    }
}
