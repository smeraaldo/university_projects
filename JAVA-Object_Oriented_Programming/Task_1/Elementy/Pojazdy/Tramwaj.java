package Elementy.Pojazdy;

import Elementy.LiniaTramwajowa;
import Elementy.Pasażer;
import Elementy.Pojazd;
import Elementy.Przystanek;
import Main.Kolejka;
import Zdarzenia.ZdarzenieTramwajowe;

public class Tramwaj extends Pojazd {
    private static int liczbaMiejść;
    private boolean wprzód; // W którą stronę swojej trasy jedzie Tramwaj.

    private Pasażer[] pasażerowie;
    private int liczbaPasażerów;

    public Tramwaj(int numer, LiniaTramwajowa liniaTramwajowa, boolean wprzód) {
        super(numer, liniaTramwajowa);
        this.wprzód = wprzód;
        pasażerowie = new Pasażer[liczbaMiejść];
    }

    public static void setLiczbęMiejśćWTramwaju(int liczbaMiejść) {
        Tramwaj.liczbaMiejść = liczbaMiejść;
    }

    public static int getLiczbęMiejśćWTramwaju() {
        return liczbaMiejść;
    }

    public boolean czyPusty() {
        return liczbaPasażerów == 0;
    }

    public boolean czyPełny() {
        return liczbaPasażerów == liczbaMiejść;
    }

    public void setPasażer(Pasażer pasażer) {
        ++liczbaPasażerów;
        pasażerowie[liczbaPasażerów - 1] = pasażer;
    }

    public void wyczyśćPasażerów() {
        pasażerowie = new Pasażer[liczbaMiejść];
    }

    public void wypuśćPasażerów(ZdarzenieTramwajowe zd) {
        Przystanek przystanek = zd.getPrzystanek();

        // Idziemy po wszystkich pasażerach tramwaju i gdy ktoś chce wyjść na tym przystanku, wypuszczamy go.
        int i = 0;
        while (!(przystanek.czyPełny()) && i < liczbaPasażerów) {
            if (pasażerowie[i].getPrzystanek() == przystanek) {
                // Znaleźliśmy pasażera, który chce wyjść na tym przystanku, więc dodajemy do przystanku pasażera.
                przystanek.setPasażer(pasażerowie[i]);

                // Trzeba obsłużyć pasażera.
                zd.obsłużPasażera(false, pasażerowie[i]);

                // Usuwamy pasażera z Tramwaju: zamieniamy go ostatnim elementem tablicy.
                pasażerowie[i] = pasażerowie[liczbaPasażerów - 1];
                pasażerowie[liczbaPasażerów - 1] = null; // Musimy ten ostatni element zrobić null'em.
                --liczbaPasażerów;
            } else {
                // Zwiększamy tylko w tym przypadku, gdy nie znaleźliśmy pasażera, bo ostatni mógł chcieć wyjść.
                ++i;
            }
        }
    }

    public void uruchomTramwaje(Kolejka kolejka, int dzień, int czas) {
        Przystanek[] przystanki = super.getLiniaTramwajowa().getPrzystanki();
        // Zmienna oznacza stronę, w którą wyjechał tramwaj początkowo.
        boolean koniec = wprzód;

        while (czas <= 1380 || koniec != wprzód) {
            // Określamy kierunek iteracji i początkową wartość indeksu oraz kroku.
            int startIdx = wprzód ? 0 : przystanki.length - 1;
            int endIdx = wprzód ? przystanki.length : -1;
            int step = wprzód ? 1 : -1;

            for (int i = startIdx; i != endIdx; i += step) {
                // Jeżeli kolejka jest pełna, zwiększamy jej rozmiar dwukrotnie.
                if (kolejka.czyKolejkaJestPełna()) {
                    kolejka.zwiększRozmiarKolejki();
                }

                // Dodajemy zdarzenie do kolejki.
                kolejka.dodajZdDoKolejki(new ZdarzenieTramwajowe(dzień, czas, this, przystanki[i], i, wprzód));

                // Dodawanie czasu.
                // Najpierw sprawdzamy, czy to jest ostatni przystanek.
                if (i == endIdx - step) {
                    // To jest ostatni przystanek, więc robimy pobyt na pętli.
                    czas += getLiniaTramwajowa().getCzasDojazdu(przystanki.length - 1);
                    // Teraz trzeba jechać z powrotem, więc zmieniamy "wprzód".
                    wprzód = !wprzód;
                } else if (wprzód) {
                    // Jeżeli nie i tramwaj jedzie wprzód, to dodajemy czas z indeksem i.
                    czas += getLiniaTramwajowa().getCzasDojazdu(i);
                } else {
                    // Jeżeli tramwaj jedzie nie wprzód, to dodajemy z indeksem i - 1.
                    czas += getLiniaTramwajowa().getCzasDojazdu(i - 1);
                }
            }
        }
    }
}
