package aenu.ax360e;

import org.junit.Test;

import static org.junit.Assert.assertEquals;

public class VirtualControlBoundsTest {
    @Test
    public void preservesVisiblePositionsAndClampsBothEdges() {
        assertEquals(40, VirtualControl.fit_position(40, 100, 20, 300));
        assertEquals(20, VirtualControl.fit_position(-20, 100, 20, 300));
        assertEquals(200, VirtualControl.fit_position(250, 100, 20, 300));
    }

    @Test
    public void oversizedControlsStartAtTheVisibleEdge() {
        assertEquals(20, VirtualControl.fit_position(10, 400, 20, 300));
    }
}
