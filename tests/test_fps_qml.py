"""Offscreen PySide6 checks. Run after both python build.py and python build.py carplay."""
import os
import unittest
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
os.environ.setdefault("QT_QUICK_BACKEND", "software")
from PySide6.QtCore import QPoint, QRectF, Qt, QUrl
from PySide6.QtGui import QFont, QFontDatabase, QGuiApplication
from PySide6.QtQuick import QQuickItem, QQuickView
from PySide6.QtTest import QTest

BUILD = Path(__file__).resolve().parents[1] / "build"


class CarPlayFps(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app = QGuiApplication.instance() or QGuiApplication([])
        # On Windows the offscreen plugin can have an empty font database.
        # Test real digits, not the last-resort square placeholders.
        if not QFontDatabase.families() and os.name == "nt":
            fonts = Path(os.environ["WINDIR"]) / "Fonts"
            for name in ("arial.ttf", "arialbd.ttf"):
                QFontDatabase.addApplicationFont(str(fonts / name))
            cls.app.setFont(QFont("Arial"))
        if not QFontDatabase.families():
            raise RuntimeError("Qt needs a font to render the FPS digits")

    def test_packaged_pages(self):
        for package in ("pkg", "carplay/pkg"):
            with self.subTest(package=package):
                self.check_page(BUILD / package / "qml" / "main.qml")

    def check_page(self, page):
        view = QQuickView()
        self.addCleanup(view.close)
        view.setSource(QUrl.fromLocalFile(str(page)))
        self.assertEqual(view.status(), QQuickView.Ready, [e.toString() for e in view.errors()])
        view.show()
        plane = view.rootObject()
        badge = plane.findChild(QQuickItem, "fpsBadge")
        digits = plane.findChild(QQuickItem, "fpsDigits")
        self.assertIsNotNone(badge)
        self.assertIsNotNone(digits)

        def tell(**values):
            for name, value in values.items():
                self.assertTrue(plane.setProperty(name, value), name)
            QTest.qWait(30)

        tell(safeX=10, safeY=56, safeWidth=748, safeHeight=856, freeY=56,
             layoutState=4, car=2, size=2, pictureHeight=856, live=2)
        self.assertEqual(plane.property("videoFps"), -2)
        self.assertFalse(badge.isVisible())
        commands = []
        plane.command.connect(lambda what, value: commands.append((what, value)))
        for height, top in ((856, 56), (480, 244)):
            for rate in (-1, 0, 120, 60):
                tell(pictureHeight=height, videoFps=rate)
                self.assertTrue(digits.isVisible())
                self.assertEqual(digits.property("text"), "--" if rate < 0 else str(rate))
                bounds = badge.mapRectToScene(badge.boundingRect())
                self.assertEqual(bounds, QRectF(710, top, 48, 48))
                self.assertTrue(bounds.contains(digits.mapRectToScene(digits.boundingRect())))
            self.assertEqual(digits.property("color").name(), "#39ff75")
            image = view.grabWindow()
            self.assertFalse(image.isNull())
            scale = image.devicePixelRatio()
            self.assertTrue(any(image.pixelColor(round(x * scale), round(y * scale)).name() == "#39ff75"
                                for x in range(710, 758) for y in range(top, top + 48)))
            commands.clear()
            QTest.mouseClick(view, Qt.LeftButton, Qt.NoModifier, QPoint(734, top + 24))
            self.assertEqual(commands, [(3, 1)])

        tell(videoFps=-2)
        self.assertFalse(badge.isVisible())
        tell(videoFps=60, live=0)
        self.assertFalse(badge.isVisible())
        tell(live=2, pictureHeight=856, layoutState=3)
        self.assertFalse(badge.isVisible())


if __name__ == "__main__":
    unittest.main()
