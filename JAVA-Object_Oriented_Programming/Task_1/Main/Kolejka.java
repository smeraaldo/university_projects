package Main;

import Elementy.LiniaTramwajowa;
import Elementy.Pasażer;
import Elementy.Przystanek;
import Elementy.Pojazdy.Tramwaj;
import Main.Interfejsy.Kolejki;
import Zdarzenia.Zdarzenie;
import Zdarzenia.ZdarzeniePasażerowe;

import java.util.Arrays;
import java.util.Comparator;

public class Kolejka implements Kolejki {
    private final Symulacja sym;    // Musimy wiedzieć, do jakiej symulacji należy kolejka.

    private Zdarzenie[] tablicaZdarzeń;
    private int wypełnionośćKolejki;

    private final Pasażer[] pasażerowie;
    private final int liczbaPasażerów;

    private int aktualnyCzas;

    public Kolejka(Symulacja symulacja) {
        /* Myślę, że 1000 jest optymalnym znaczeniem dla początkowego rozmiaru kolejki,
        *  bo jeżeli zaczynać z 1, to będzie za dużo zwiększeń. */
        this.tablicaZdarzeń = new Zdarzenie[1000];
        this.wypełnionośćKolejki = 0;
        this.sym = symulacja;
        this.pasażerowie = new Pasażer[sym.getLiczbaPasażerów()];
        this.liczbaPasażerów = sym.getLiczbaPasażerów();

        this.aktualnyCzas = 0;
    }

    @Override
    public boolean czyKolejkaJestPełna() {
        return tablicaZdarzeń.length == wypełnionośćKolejki;
    }

    // Zwiększenie rozmiaru tablicy zdarzeń dwukrotnie.
    @Override
    public void zwiększRozmiarKolejki() {
        tablicaZdarzeń = Arrays.copyOf(tablicaZdarzeń, tablicaZdarzeń.length * 2);
    }

    @Override
    public void dodajZdDoKolejki(Zdarzenie zdarzenie) {
        tablicaZdarzeń[wypełnionośćKolejki] = zdarzenie;
        ++wypełnionośćKolejki;
    }

    private void wypełnijKolejkęTramwajami(LiniaTramwajowa lt) {
        int liczbaTramwajów = lt.getLiczbaTramwajów();
        int dzień = sym.getAktualnyDzień();

        // Dodajemy wszystkie zdarzenia tramwajowe do kolejki.
        if (liczbaTramwajów > 0) {
            // Odstęp między tramwajami jednej linii.
            int odstęp = lt.obliczCzasNaTrasie() * 2 / liczbaTramwajów;

            int ograniczenie;
            // Jeżeli liczbaTramwajów jest nieparzysta, to musimy dodać jeszcze jeden tramwaj z przodu.
            boolean dodatek = false;
            if (liczbaTramwajów % 2 == 0) {
                ograniczenie = liczbaTramwajów / 2;
            } else {
                dodatek = true;
                ograniczenie = (liczbaTramwajów - 1) / 2;
            }

            // 100 tramwajów linii numer 0 będą miały numery z [0, 99],
            // kolejne 100 tramwajów linii numer 1 miały numery z [100, 199], czyli musimy mieć zmienną numerLt.
            int numerLt = lt.getNumer() * 100;

            // Robimy pętlę, póki nie pozostanie 0 tramwajów lub nie skończy się dzień (1380 minut = 23:00).
            for (int i = 0; i < ograniczenie && 360 + odstęp * i < 1380; ++i) {
                Tramwaj tramwaj1 = new Tramwaj(2 * i + numerLt, lt, true);
                Tramwaj tramwaj2 = new Tramwaj(2 * i + numerLt + 1, lt, false);

                // Przy pierwszej iteracji tramwaje wyjeżdżą o 6:00, a potem o 6:00 + odstęp * i(= liczbę iteracji).
                tramwaj1.uruchomTramwaje(this, dzień, 360 + odstęp * i);
                tramwaj2.uruchomTramwaje(this, dzień, 360 + odstęp * i);

                // Dodajemy tramwaje też do linii tramwajowej.
                lt.dodajTramwaj(tramwaj1);
                lt.dodajTramwaj(tramwaj2);
            }

            // Jeżeli dodatek == true, musimy obsługiwać jeszcze jeden tramwaj.
            if (dodatek && 360 + odstęp * ograniczenie < 1380) {
                Tramwaj tramwaj = new Tramwaj(2 * ograniczenie + numerLt, lt, true);
                tramwaj.uruchomTramwaje(this, dzień, 360 + odstęp * ograniczenie);

                lt.dodajTramwaj(tramwaj);
            }
        }
    }

    private void wypełnijKolejkęPasażerami() {
        int dzień = sym.getAktualnyDzień();
        Przystanek[] przystanki = sym.getPrzystanki();

        // Idziemy po wszystkich pasażerach i inicjalizujemy ich. Już będą z losowanym przystankiem i losowaną godziną.
        for (int i = 0; i < liczbaPasażerów; ++i) {
            pasażerowie[i] = new Pasażer(i, przystanki);

            // A potem dodajemy do kolejki.
            dodajZdDoKolejki(new ZdarzeniePasażerowe(dzień, pasażerowie[i], pasażerowie[i].getPrzystanek()));
        }
    }

    @Override
    public void wypełnijKolejkę() {
        int liczbaLinii = sym.getLiczbaLinii();
        LiniaTramwajowa[] linieTramwajowe = sym.getLinieTramwajowe();

        // Uruchomiamy tramwaje dla wszystkich linij.
        for (int i = 0; i < liczbaLinii; ++i) {
            wypełnijKolejkęTramwajami(linieTramwajowe[i]);
        }

        // Rozstawiamy pasażerów do przystanków.
        wypełnijKolejkęPasażerami();

        // Zmniejszamy rozmiar kolejki do wypełnionego, a potem sortujemy ją.
        tablicaZdarzeń = Arrays.copyOf(tablicaZdarzeń, wypełnionośćKolejki);
        Arrays.sort(tablicaZdarzeń, Comparator.comparing(Zdarzenie::getCzas));
    }

    @Override
    public void uruchomKolejkę() {
        for (int k = 0; k < wypełnionośćKolejki; k++) {
            // Próba pobrania zdarzenia z pustej kolejki powinna być wychwytywana asercją.
            assert tablicaZdarzeń[k] != null;

            tablicaZdarzeń[k].obsłużZdarzenie();
            aktualnyCzas = tablicaZdarzeń[k].getCzas();
        }

        // Po uruchomianiu trzeba wyczyść pasażerów z przystanków i tramwajów, a potem i linii tramwajowe.
        wyczyśćPrzystankiITramwaje();
    }

    private void wyczyśćPrzystankiITramwaje() {
        Przystanek[] przystanki = sym.getPrzystanki();
        LiniaTramwajowa[] linieTramwajowe = sym.getLinieTramwajowe();

        // Idziemy po wszystkich przystankach i gdy jakiś jest niepusty, to wyczyszczamy go.
        for (Przystanek przystanek : przystanki) {
            if (!przystanek.czyPusty())
                przystanek.wyczyśćPasażerów(sym.getAktualnyDzień(), aktualnyCzas);
        }

        // Idziemy po wszystkich liniach tramwajowych.
        for (LiniaTramwajowa liniaTramwajowa : linieTramwajowe)
            liniaTramwajowa.wyczyśćTramwaje();
    }
}
