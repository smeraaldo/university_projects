package Elementy;

import Elementy.Pojazdy.Tramwaj;
import Zdarzenia.ZdarzenieTramwajowe;

import static Main.Losowanie.losuj;

public class Pasażer {
    private Przystanek przystanek;  // Chętny przystanek (na początku: przystanek w pobliżu którego mieszka pasażer).
    private final int numer;
    private int czas;   // Czas, kiedy pasażer został dodany do przystanku. Przyda się dla liczenia statystyki.

    public Pasażer(int numer, Przystanek[] przystanki) {
        this.przystanek = przystanki[losuj(0, przystanki.length - 1)];
        this.numer = numer;
    }

    public int getCzas() {
        return czas;
    }

    public int getNumer() {
        return numer;
    }

    public Przystanek getPrzystanek() {
        return przystanek;
    }

    public void setCzas(int czas) {
        this.czas = czas;
    }

    public void losujPrzystanek(ZdarzenieTramwajowe zd) {
        Tramwaj tramwaj = zd.getTramwaj();
        int idPrzystanku = zd.getIdPrzystanku(); // ID przystanku, na którym jest tramwaj podczas zdarzenia.
        int idChętnegoPrzystanku; // ID przystanku, który zostanie wybrany.
        int idOstatniegoPrzystanku = tramwaj.getLiniaTramwajowa().getPrzystanki().length - 1;

        // Jeżeli tramwaj jedzie wprzód, musimy losować z następnego przystanku po aktualnym i do ostatniego.
        if (zd.isWprzód()) {
            idChętnegoPrzystanku = losuj(idPrzystanku + 1, idOstatniegoPrzystanku);
        } else { // Jeżeli nie wprzód, losujemy z pierwszego i do aktualnego
            idChętnegoPrzystanku = losuj(0, idPrzystanku - 1);
        }

        przystanek = tramwaj.getLiniaTramwajowa().getPrzystanki()[idChętnegoPrzystanku];
    }
}
