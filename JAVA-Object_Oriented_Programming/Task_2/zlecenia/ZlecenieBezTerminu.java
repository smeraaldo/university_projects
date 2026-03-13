package zlecenia;

import elementy.Akcja;
import inwestorzy.Inwestor;

public class ZlecenieBezTerminu extends Zlecenie {
    public ZlecenieBezTerminu(boolean typ, Akcja akcja, int liczbaAkcji, int limitCeny, Inwestor inw) {
        super(typ, akcja, liczbaAkcji, limitCeny, inw);
    }
}
