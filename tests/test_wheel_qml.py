"""Offscreen check of the packaged dashboard. Run after python build.py."""
import unittest

if __package__:
    from . import test_fps_qml as fps
else:
    import test_fps_qml as fps

from PySide6.QtCore import Qt, QUrl
from PySide6.QtQuick import QQuickItem, QQuickView
from PySide6.QtTest import QTest


class WheelMap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        fps.CarPlayFps.setUpClass()

    def test_map_view(self):
        view = QQuickView()
        self.addCleanup(view.close)
        view.setSource(QUrl.fromLocalFile(str(fps.BUILD / "pkg/qml/main.qml")))
        self.assertEqual(view.status(), QQuickView.Ready, [e.toString() for e in view.errors()])
        view.show()
        plane = view.rootObject()

        def tell(**values):
            for name, value in values.items():
                self.assertTrue(plane.setProperty(name, value), name)
            QTest.qWait(30)

        def item(name):
            found = plane.findChild(QQuickItem, name)
            self.assertIsNotNone(found, name)
            return found

        tell(safeX=10, safeY=56, safeWidth=748, safeHeight=856, freeY=56,
             greeted=True, pace=0, layoutState=4, page="wheel", map=5, kind=1, mapRows=384)
        map_view = item("mapView")
        self.assertTrue(map_view.isEnabled())
        self.assertEqual(map_view.property("current"), 0)
        box = item("box")
        previous = 0
        for name in ("map", "part", "mapView", "chip", "gauge", "wheelNote"):
            row = item(name)
            self.assertTrue(row.isVisible(), name)
            bounds = row.mapRectToItem(box, row.boundingRect())
            self.assertTrue(box.boundingRect().contains(bounds), (name, bounds))
            self.assertGreaterEqual(bounds.top(), previous, name)
            previous = bounds.bottom()

        # Repeater delegates are visual children outside QObject.findChild's tree.
        def descendants(parent):
            for child in parent.childItems():
                yield child
                yield from descendants(child)

        buttons = {b.objectName(): b for b in descendants(map_view) if b.objectName()}
        choices = [buttons["mapView%d" % i] for i in range(3)]
        self.assertEqual([b.property("label") for b in choices], ["Original", "Ahead", "More ahead"])
        commands = []
        plane.command.connect(lambda what, value: commands.append((what, value)))

        def tap(index, expected):
            commands.clear()
            button = choices[index]
            point = button.mapToScene(button.boundingRect().center()).toPoint()
            QTest.mouseClick(view, Qt.LeftButton, Qt.NoModifier, point)
            self.assertEqual(commands, expected)

        for index in (1, 2, 0):
            tap(index, [(46, index)])
            tell(mapView=index)  # echo the choice from the native shell
            self.assertTrue(choices[index].property("chosen"))
            tap(index, [])
        for state, kind in ((0, 1), (5, 0), (5, 2)):
            tell(map=state, kind=kind)
            self.assertFalse(map_view.isEnabled())
            tap(1, [])

        tell(map=5, kind=1, mapView=1, mapRows=384)
        self.assertIn("Restart", map_view.property("detail"))
        tell(mapRequestedRows=576)
        self.assertIn("Only 384", map_view.property("detail"))
        tell(mapRows=-1)
        self.assertIn("Original", map_view.property("detail"))
        tell(mapRows=0)
        self.assertIn("Waiting", map_view.property("detail"))
        tell(mapRows=576)
        self.assertIn("576", map_view.property("detail"))
        for kind in (0, 2):
            tell(kind=kind, map=6)
            self.assertFalse(map_view.isEnabled())
            self.assertIn("Restart", map_view.property("detail"))
            self.assertIn("Restart", item("map").property("detail"))
            tap(2, [])


if __name__ == "__main__":
    unittest.main()
