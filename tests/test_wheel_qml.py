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

        tell(safeX=10, safeY=56, safeWidth=748, safeHeight=856, freeY=56, greeted=True,
             pace=0, layoutState=4, page="wheel", map=5, kind=1, mapRows=384, mapRequestedRows=384)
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

        def options(control, labels):
            buttons = {b.objectName(): b for b in descendants(control) if b.objectName()}
            result = [buttons[control.objectName() + str(i)] for i in range(len(labels))]
            for button, label in zip(result, labels):
                self.assertEqual(button.property("label"), label)
                self.assertTrue(button.isVisible())
                self.assertAlmostEqual(button.width(), (control.width() - 8) / len(labels), places=3)
                text = next(c for c in button.childItems() if c.property("text") == label)
                self.assertLessEqual(text.implicitWidth(), button.width(), label)
            return result

        parts = options(item("part"), ["Map and turn", "Map", "Next turn"])
        choices = options(map_view, ["Original", "Ahead", "More ahead"])
        commands = []
        plane.command.connect(lambda what, value: commands.append((what, value)))

        def tap(button, expected=None):
            commands.clear()
            point = button.mapToScene(button.boundingRect().center()).toPoint()
            QTest.mouseClick(view, Qt.LeftButton, Qt.NoModifier, point)
            self.assertEqual(commands, [expected] if expected else [])

        def detail(expected, **values):
            tell(**values)
            message = map_view.property("detail")
            self.assertIn(expected, message)
            text = next(c for c in map_view.childItems() if c.property("text") == message)
            self.assertFalse(text.property("truncated"), message)
            self.assertLessEqual(text.implicitWidth(), text.width(), message)

        # Echo the native shell's target independently of the current stream.
        for kind, targets in enumerate(((384, 448, 480), (384, 576, 576))):
            tap(parts[kind], (7, kind + 1))
            tell(kind=kind)
            self.assertTrue(map_view.isEnabled())
            self.assertTrue(parts[kind].property("chosen"))
            for index in (1, 2, 0):
                tap(choices[index], (46, index))
                target = targets[index]
                tell(mapView=index, mapTargetRows=target)
                self.assertTrue(choices[index].property("chosen"))
                tap(choices[index])
                if kind == 1 and index == 0:
                    detail("Centred")
                elif kind == 1 and index == 2:
                    detail("640 x 576 at original scale")  # same stream, immediate switch
                    continue
                else:
                    detail("Restart Sensus for %d rows" % target)
                if index:
                    detail("Waiting for %d rows" % target, mapRequestedRows=target, mapRows=0)
                    detail("Only 384", mapRows=384)
                    detail("Other size", mapRows=-1)
                detail("640 x %d at original scale" % target, mapRequestedRows=target, mapRows=target)

        # A previous map-only stream cannot supply the combined turn-card layout.
        tap(choices[1], (46, 1))
        tell(mapView=1, mapRows=576, mapRequestedRows=576, mapTargetRows=576)
        tap(parts[0], (7, 1))
        detail("Restart Sensus for 448 rows", kind=0, map=6, mapTargetRows=448)
        self.assertIn("Restart", item("map").property("detail"))
        self.assertTrue(map_view.isEnabled())
        detail("640 x 448", map=5, mapRequestedRows=448, mapRows=448)
        tap(choices[2], (46, 2))
        detail("Received 448 of 480", mapView=2, mapTargetRows=480, mapRequestedRows=480)
        tap(parts[2], (7, 3))
        detail("Restart Sensus for 384 rows", kind=2, map=6, mapTargetRows=384)
        self.assertFalse(map_view.isEnabled())
        tap(choices[1])
        detail("Select a map", map=5, mapRequestedRows=384, mapRows=384)
        self.assertFalse(map_view.isEnabled())
        tap(choices[0])
        for kind in (0, 1):
            detail("Turn on", map=0, kind=kind)
            self.assertFalse(map_view.isEnabled())
            tap(choices[1])


if __name__ == "__main__":
    unittest.main()
