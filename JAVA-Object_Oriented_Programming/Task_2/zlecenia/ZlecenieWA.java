package zlecenia;

import elementy.Akcja;
import inwestorzy.Inwestor;

public class ZlecenieWA extends Zlecenie {
    public ZlecenieWA(boolean typ, Akcja akcja, int liczbaAkcji, int limitCeny, Inwestor inw) {
        super(typ, akcja, liczbaAkcji, limitCeny, inw);
    }
}
