import unittest
from replay_02431 import parse, replay, transition, target

S='(org.qt-project.QtWidgets) QStyleSheetStyle::renderRule | (org.qt-project.QtWidgets) QHash<QRenderRule>::operatorIndexImpl'
A=('ALLOC',40,S); F=('FREE',40,'free'); B=('ALLOC',40,'other'); K=('artifact',42,0x100)
class Controls(unittest.TestCase):
    def test_01(self): self.assertEqual(replay([A]),(1,A,'LIVE'))
    def test_02(self): self.assertEqual(replay([A,F]),(1,None,'ABSENT'))
    def test_03(self): self.assertEqual(transition(K,K,[A],[A,F,A]),'REUSED')
    def test_04(self): self.assertEqual(transition(K,('artifact',43,0x100),[A],[A]),'UNKNOWN')
    def test_05(self):
        self.assertEqual(replay([A,F,B]),(2,B,'LIVE'))
        self.assertEqual(transition(K,K,[A],[A,F,B]),'REUSED')
    def test_06(self): self.assertEqual(target(A,48),'TARGET')
    def test_07(self): self.assertEqual(target(('ALLOC',40,'(org.qt-project.QtWidgets) QWidget::show'),48),'NO_OBSERVED_MATCH')
    def test_08(self): self.assertEqual(replay([A],False)[2],'UNKNOWN')
    def test_09(self): self.assertEqual(target(('ALLOC',40,'(org.qt-project.QtWidgets) 0x123'),48),'UNKNOWN')
    def test_10(self):
        self.assertEqual(target(A,64),'NO'); self.assertEqual(target(('ALLOC',48,S),48),'NO'); self.assertEqual(target(A),'PATH_ONLY')
    def test_11(self): self.assertEqual(replay([]),(0,None,'ABSENT'))
    def test_12(self):
        self.assertEqual(replay([A,A])[2],'UNKNOWN'); self.assertEqual(replay([F,A])[2],'UNKNOWN')
        self.assertEqual(transition(K,K,[A,F],[B,F]),'UNKNOWN')
        with self.assertRaises(ValueError): parse('malloc_history Report Version:  2.0\nALLOC garbage',0x100)
        with self.assertRaises(ValueError): parse('malloc_history Report Version:  2.0\nALLOC 0x100-0x110 [size=40]: bad',0x100)
if __name__=='__main__': unittest.main(verbosity=2)
