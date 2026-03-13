package Zdarzenia;

import Main.Symulacja;
import Elementy.Pasażer;
import Elementy.Pojazdy.Tramwaj;
import Elementy.Przystanek;

/* Klasa obsługuje zdarzenia tramwajowe: odbywanie tramwaju na przystanku,
*  wchodzenie/wychodzenie pasażeru do/z tramwaju. */

public class ZdarzenieTramwajowe extends Zdarzenie{
    private final Tramwaj tramwaj;
    private final Przystanek przystanek;

    private final boolean wprzód;
    private final int idPrzystanku; // ID aktualnego przystanku z Linii tramwajowej.

    public ZdarzenieTramwajowe(int dzień, int czas, Tramwaj tramwaj, Przystanek prz, int idPrz, boolean wprzód) {
        super(dzień, czas);
        this.tramwaj = tramwaj;
        this.przystanek = prz;
        this.idPrzystanku = idPrz;
        this.wprzód = wprzód;
    }

    public int getIdPrzystanku() {
        return idPrzystanku;
    }

    public Przystanek getPrzystanek() {
        return przystanek;
    }

    public Tramwaj getTramwaj() {
        return tramwaj;
    }

    public boolean isWprzód() {
        return wprzód;
    }

    public boolean czyNieOstatniPrzystanek() {
        // Jeżeli tramwaj jedzie wprzód, to ostatni przystanek jest o indeksie przystanki.length - 1.
        if (wprzód) {
            return idPrzystanku != tramwaj.getLiniaTramwajowa().getPrzystanki().length - 1;
        } else { // Jeżeli nie wprzód, to 0.
            return idPrzystanku != 0;
        }
    }

    @Override
    public void obsłużZdarzenie() {
        String czasIDzień = konwertujDzień() + konwertujCzas() + ":";
        String prz = " przyjechał na przystanek " + przystanek + ".";
        int nrL = tramwaj.getLiniaTramwajowa().getNumer();
        String nrT = " (nr bocz. " + tramwaj.getNumer() + ")";

        // Wyświetlamy informację o tym, że tramwaj przyjechał na przystanek.
        System.out.println(czasIDzień + " Tramwaj linii " + nrL  + nrT + prz);

        // Wypuszczanie pasażerów, ale tylko w tym przypadku, gdy przystanek nie jest pełny.
        if (!(przystanek.czyPełny()))
            tramwaj.wypuśćPasażerów(this);

        // Wpuszczanie pasażerów, ale tylko w tym przypadku, gdy to nie jest ostatni przystanek.
        if (czyNieOstatniPrzystanek() && !(przystanek.czyPusty()))
            przystanek.oddajPasażerów(this);
    }

    // Wyświetla wchodzenie/wychodzenie do/z tramwaju pasażera.
    public void obsłużPasażera(boolean wsiada, Pasażer pasażer) {
        String czasIDzień = konwertujDzień() + konwertujCzas() + ":";
        int nrP = pasażer.getNumer();
        int nrL = tramwaj.getLiniaTramwajowa().getNumer();
        String nrT = " (nr bocz. " + tramwaj.getNumer() + ")";

        if (wsiada) {
            String prz = " z zamiarem dojechania do przystanku " + pasażer.getPrzystanek() + ".";
            System.out.println(czasIDzień + " Pasażer " + nrP + " wsiadł do tramwaju linii " + nrL + nrT + prz);

            /* Sygnalizujemy, że rozpoczął się przejazd. Tutaj może być zamieszanie, czy przejazd to wsiadanie lub
            *  wysiadanie z tramwaju. Ja myślę, że to jest wsiadanie, bo, nawet gdy zakończy się dzień, pasażer
            *  jakoś wysiądzie z tramwaju, ale my to nie symulujemy, więc lepiej liczyć po prostu wsiadania. */
            Symulacja.zwiększŁączneLiczbyPrzejazdów(getDzień());
        } else {
            String prz = " na przystanku " + przystanek + ".";
            System.out.println(czasIDzień + " Pasażer " + nrP + " wysiadł z tramwaju linii " + nrL + nrT + prz);

            // Ustawiamy czas, kiedy pasażer został dodany do przystanku, dla pasażera.
            pasażer.setCzas(getCzas());
        }
    }
}


