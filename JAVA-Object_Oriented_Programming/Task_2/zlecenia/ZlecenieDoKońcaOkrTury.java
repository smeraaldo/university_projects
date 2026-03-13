package zlecenia;

import elementy.Akcja;
import inwestorzy.Inwestor;

import static main.Losowanie.losuj;

public class ZlecenieDoKońcaOkrTury extends Zlecenie {
    // Zlecenie pozostaje w systemie do końca określonej tury, chyba że wcześniej zostanie zrealizowane w całości.
    private final int nrOkreślonejTury;

    public ZlecenieDoKońcaOkrTury(boolean typ, Akcja akcja, int lAkcji, int limitCeny, Inwestor inw, int nr) {
        super(typ, akcja, lAkcji, limitCeny, inw);

        // nr — numerAktualnej tury. Zakładam, że zlecenie może być wykonane w aktualnej turze.
        nrOkreślonejTury = losuj(nr, nr + 100);
    }

    public int getNrOkreślonejTury() {
        return nrOkreślonejTury;
    }
}
