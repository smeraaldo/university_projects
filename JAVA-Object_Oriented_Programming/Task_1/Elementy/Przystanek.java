package Elementy;

import Elementy.Pojazdy.Tramwaj;
import Main.Symulacja;
import Zdarzenia.ZdarzenieTramwajowe;

public class Przystanek {
    private final String nazwa;

    // Wspólna dla wszystkich przystanków pojemność.
    private static int pojemność;
    private Pasażer[] pasażerowie;
    private int liczbaPasażerów;

    public Przystanek(String nazwa) {
        this.nazwa = nazwa;
        this.pasażerowie = new Pasażer[pojemność];
    }

    public String toString() {
        return nazwa;
    }

    public static void setPojemnośćPrzystanków(int pojemność) {
        Przystanek.pojemność = pojemność;
    }

    public void setPasażer(Pasażer pasażer) {
        ++liczbaPasażerów;
        pasażerowie[liczbaPasażerów - 1] = pasażer;
    }

    public static int getPojemnośćPrzystanków() {
        return pojemność;
    }

    public boolean czyPusty() {
        return liczbaPasażerów == 0;
    }

    public boolean czyPełny() {
        return liczbaPasażerów == pojemność;
    }

    public void wyczyśćPasażerów(int dzień, int czas) {
        // Musimy jeszcze dodać czas czekania nawet w tym przypadku, gdy pasażer nie doczekał się tramwaju.
        for (int i = 0; i < liczbaPasażerów; ++i) {
            Symulacja.zwiększŁącznąLiczbęCzekania(dzień,czas - pasażerowie[i].getCzas());
        }

        pasażerowie = new Pasażer[pojemność];
        liczbaPasażerów = 0;
    }

    /* Będziemy oddawali pasażerów z początku, bo, według mnie, nie ma sensu oddawać pasażerów z końca, ponieważ
    *  wtedy pasażery, którzy tylko wysiedli z tramwaju, od razu wrócą do niego, i to jest trochę bez sensu.
    *  Oczywiście, że gdy na przystanku nie było pasażerów przed przybyciem (czyli wszystkie pasażery przystanku
    *  = pasażery, którzy tylko wysiedli z tramwaju), to wszyscy wsiadą do tramwaju z powrotem (co jest poprawne). */
    public void oddajPasażerów(ZdarzenieTramwajowe zd) {
        Tramwaj tramwaj = zd.getTramwaj();

        while (liczbaPasażerów != 0 && !(tramwaj.czyPełny())) {

            // Dodajemy pasażera do tramwaju.
            tramwaj.setPasażer(pasażerowie[0]);

            // Losujemy ID następnego przystanku dla pasażeru i ustawiamy go.
            pasażerowie[0].losujPrzystanek(zd);

            // Trzeba obsłużyć pasażera.
            zd.obsłużPasażera(true, pasażerowie[0]);

            // Sygnalizujemy, ile czasu czekał pasażer.
            Symulacja.zwiększŁącznąLiczbęCzekania(zd.getDzień(), zd.getCzas() - pasażerowie[0].getCzas());

            // Usuwamy pasażera z przystanku.
            System.arraycopy(pasażerowie, 1, pasażerowie, 0, liczbaPasażerów - 1);
            --liczbaPasażerów;
        }
    }
}
