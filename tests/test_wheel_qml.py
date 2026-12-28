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
             pace=0, layoutState=4, page="wheel", map=5, kind=1,
             mapRows=384, mapShownRows=384, mapRequestedRows=384)
        map_view, full = item("mapView"), item("mapFull")
        self.assertEqual(full.property("name"), "Full height")
        self.assertEqual(plane.property("mapFull"), 0)
        self.assertFalse(full.property("on"))
        self.assertTrue(map_view.isEnabled())
        self.assertEqual(map_view.property("current"), 0)
        box = item("box")
        previous = 0
        for name in ("tabs", "map", "part", "mapView", "mapFull", "chip", "gauge", "wheelNote"):
            row = item(name)
            self.assertTrue(row.isVisible(), name)
            bounds = row.mapRectToItem(box, row.boundingRect())
            self.assertTrue(box.boundingRect().contains(bounds), (name, bounds))
            self.assertGreaterEqual(bounds.top(), previous, name)
            previous = bounds.bottom()
        note = item("wheelNote")
        self.assertFalse(note.property("truncated"))
        self.assertLessEqual(note.property("contentHeight"), note.height())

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
            self.assertIn(expected, map_view.property("detail"))
            for control in (map_view, full, item("map")):
                message = control.property("detail")
                if message:
                    text = next(c for c in control.childItems() if c.property("text") == message)
                    self.assertFalse(text.property("truncated"), message)
                    self.assertLessEqual(text.implicitWidth(), text.width(), message)

        # Native echoes distinguish requested, received and visible rows.
        targets = (((384, 704, 704), (384, 576, 576)),
                   ((448, 704, 704), (448, 576, 576)))
        for kind in (0, 1):
            tap(parts[kind], (7, kind + 1))
            tell(kind=kind)
            self.assertTrue(map_view.isEnabled())
            self.assertTrue(full.isEnabled())
            self.assertTrue(parts[kind].property("chosen"))
            for enabled, shown in ((0, 384), (1, 440)):
                if enabled:
                    tap(full, (47, 1))
                    detail("Restart Sensus for 448 rows", mapFull=1, mapTargetRows=448)
                self.assertEqual(full.property("on"), bool(enabled))
                for index in (1, 2, 0):
                    tap(choices[index], (46, index))
                    target = targets[enabled][kind][index]
                    tell(mapView=index, mapTargetRows=target)
                    self.assertTrue(choices[index].property("chosen"))
                    tap(choices[index])
                    if index == 1:
                        detail("Restart Sensus for %d rows" % target)
                        detail("Waiting for %d rows" % target, mapRequestedRows=target, mapRows=0)
                        detail("Only 384 rows", mapRows=384, mapShownRows=384)
                        detail("Other size", mapRows=-1)
                    detail("640 x %d · showing %d rows" % (target, shown),
                           mapRequestedRows=target, mapRows=target, mapShownRows=shown)
            tap(full, (47, 0))
            tell(mapFull=0, mapTargetRows=384, mapRequestedRows=384, mapRows=384, mapShownRows=384)
            self.assertFalse(full.property("on"))

        # Neither a map-only stream nor a previous 2.1.3 layout provides 704 rows.
        tap(choices[1], (46, 1))
        tell(mapView=1, mapRows=576, mapRequestedRows=576, mapTargetRows=576)
        tap(parts[0], (7, 1))
        detail("Restart Sensus for 704 rows", kind=0, map=6, mapTargetRows=704)
        self.assertIn("Restart", item("map").property("detail"))
        detail("Restart Sensus for 704 rows", map=5, mapRequestedRows=448, mapRows=448)
        detail("640 x 704 · showing 384 rows", mapRequestedRows=704, mapRows=704)
        tap(full, (47, 1))
        detail("640 x 704 · showing 440 rows", mapFull=1, mapShownRows=440)
        # A retained 704-row stream can still have the previous card position.
        detail("Restart Sensus to align turns at top", mapView=2, mapCardRestart=True)
        detail("Restart Sensus to align turns at top", mapRows=0, map=1)
        detail("Restart Sensus to align turns at top", mapRows=704, map=6)
        detail("640 x 704 · showing 440 rows", map=5, mapCardRestart=False)
        detail("Restart Sensus to align turns at top", mapFull=0, mapShownRows=384, mapCardRestart=True)
        detail("640 x 704 · showing 384 rows", mapCardRestart=False)

        # Switching back to Original keeps the live map until restart.
        for kind, rows in ((0, 704), (1, 576)):
            detail("Original · 448 rows after restart", kind=kind, mapView=0, mapFull=1,
                   mapRows=rows, mapRequestedRows=rows, mapShownRows=440, mapTargetRows=448)
            detail("Original · 384 rows after restart", mapFull=0, mapTargetRows=384, mapShownRows=384)

        def disabled():
            self.assertFalse(map_view.isEnabled())
            self.assertFalse(full.isEnabled())
            tap(choices[0])
            tap(full)

        tap(parts[2], (7, 3))
        detail("Restart Sensus for 384 rows", kind=2, map=6, mapTargetRows=384)
        disabled()
        detail("Select a map", map=5, mapRequestedRows=384, mapRows=384, mapShownRows=384)
        disabled()
        for kind in (0, 1):
            detail("Turn on", map=0, kind=kind)
            disabled()


if __name__ == "__main__":
    unittest.main()
