"""Dutch text rules through the ECI API: word patterns, dates, units, telephone numbers and symbols."""
import argparse
from pathlib import Path
from _reloq_eci_direct import DirectEciEngine, EciIndex, PROCESS_TAGS, SAMPLE_RATE
from test_eci_german_clock_native import phonemes, render

SAME=(('the page','de page'),('de d.e.a. komt','de d e a. komt'),('z\u0133n','zijn'),('NVDAObjects.UIA.InaccurateTextChangeEventEmittingEditableText','NVDAObjects. UIA. InaccurateTextChangeEventEmittingEditableText'),('ma 5 jan. 2026','maandag 5 januari 2026'),('nummer 45012388','nummer 4 5 0 1 2 3 8 8'),('10 euro p.p. erbij','10 euro per persoon erbij'),('2024-2025','2024 tot 2025'),('+31 6 12345678','+31 6 1 2 3 4 5 6 7 8'),('2\u00bd dl melk','2 en \u00bd deciliter melk'),('Hoofd\u00adstuk','Hoofdstuk'),('een 1/3 deel','een derde deel'),('5[6]','5 6'),('5\u20226','5 6'),('a\u00abb\u00bb','a b'),('192.168.100.200','192 punt 168 punt 100 punt 200'),('192.168.178.1','192 punt 168 punt 178 punt 1'),('10\u201312 uur','10 tot 12 uur'),('\u20135 graden','min 5 graden'),
      ('Wereldoorlog II','Wereldoorlog 2'),('van 9.00 tot 17.30','van 9:00 tot 17:30'),('di en wo open','dinsdag en woensdag open'),('1/3 deel','een derde deel'),("A4'tje en \u0160ime","A4'tje en Sime"),('2x per dag','2 keer per dag'),('23 dec. t/m 5 jan','23 december tot en met 5 januari'),('mvg','met vriendelijke groet'),('van 10-12 uur','van 10 tot 12 uur'),('19:00-21:30','19:00 tot 21:30'),('Willem III','Willem de derde'),('192.168.1.37','192 punt 168 punt 1 punt 37'),('1.250.000','1250000'),('-5 graden','min 5 graden'),('versie 2.7.0','versie 2 punt 7 punt 0'),('om 9.07 uur','om 9:07'),('nos.nl','nos punt nl'),('1.250 mensen','1250 mensen'),('5 x 3','5 keer 3'),('goed.Dan','goed. Dan'),('van 10 -12','van 10 12'),('24-12-2026','24 december 2026'),('2026-12-24','24 december 2026'),('1/2/2025','1 februari 2025'),
      ('5 km','5 kilometer'),('3kg','3 kilo'),('20 °C','20 graden celsius'),('20 m²','20 vierkante meter'),('1 min','1 minuut'),('21 min','21 minuten'),
      ('020-1234567','nul twee nul 1 2 3 4 5 6 7'),('a # b','a hekje b'))
DIFFERENT=(('Windows 10 x64','Windows 10 keer 64'),('Het IV-infuus','Het de vierde infuus'),('5 km. 3 dagen','5 km 3 dagen'),('ik ga zo, ma','ik ga zondag, maandag'),('5 km. Verder','5 km Verder'),('32-12-2026','32 december 2026'),('5 mensen','5 meter ensen'),('10-12','10 december'))
WORDS=(('met name','.0m@]'),('activering','.0ti.1ve'),("cd's",'.1des]'),('notitieboekje','.0tsi.2buk'),('veiligheidsgordel','.0hEjts.2xOr'),('longkanker','`[.1lOG'),('spijkeren','`[.1spEj'),('komt ze','`[.0s@]'),('Komt, ze','`[.1z@]'),('020-1234567','`2 `[.1ze.0v@n]'),('m.b.t. dit','`[.0mEt] `[.0b@.1trE.0kIG] `[.0tOt]'),('medische','`[.1me.0di.0s@]'),('studenten','`[.0sty.1dEn.0t@n]'),('gemeenten','`[.0x@.1men.0t@n]'),('dames','`[.1da.0m@s]'),('heengaan','`[.1hen.0xan]'),('bingo','`[.1bIG.0go]'),('opbouwen','`[.1Op.2b\'aw\'.0@n]'),('hersenschade','`[.1hEr.0s@n.2sxa.0d@]'),('onbekend','`[.2On.0b@.1kEnt]'),('huisje','`[.1h\'OE\'j.0S@]'),('reces','`[.0re.1sEs]'),('huishouden','`[.1h\'OE\'js.0h\'aw\'.0d@n]'),
       ('spelletje','`[.1spE.0l@.0tj@]'),('pakketje','`[.0pA.1kEt.0j@]'),('belangrijkste','`[.0b@.1lAG.0rEjk.0st@]'),('Facebook','`[.1fes.0buk]'),('alle','`[.1A.0l@]'),('worden','`[.1wOr.0d@n]'),('tabel','`[.0ta.1bEl]'),('Hilversum','`[.1hIl.0v@r.0sYm]'),('thuishoort','`[.1t\'OE\'js.2hort]'),('station','`[.0stA.1SOn]'),('maatschappij','`[.0mat.0sxA.1pEj]'))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--library',type=Path,required=True);args=parser.parse_args()
    engine=DirectEciEngine(args.library.resolve(),dialect=0xc0000,native_voice=True)
    try:
        engine.set_parameter(PROCESS_TAGS,1);engine.set_parameter(SAMPLE_RATE,1)
        for typed,spoken in SAME:assert phonemes(engine,typed)==phonemes(engine,spoken),(typed,phonemes(engine,typed))
        for typed,spoken in DIFFERENT:assert phonemes(engine,typed)!=phonemes(engine,spoken),typed
        for word,sounds in WORDS:assert sounds in phonemes(engine,word),(word,phonemes(engine,word))
        audio,marks=render(engine,['Op ',EciIndex(1),'24-12-2026 ',EciIndex(2),'reed ik 5 km ',EciIndex(3),'verder.',EciIndex(4)])
        places=[at for _,at in marks]
        assert [i for i,_ in marks]==[1,2,3,4] and places==sorted(set(places)) and places[-1]<=len(audio),marks
    finally:engine.close()
    print(f'Dutch text rules: {len(SAME)+len(DIFFERENT)+len(WORDS)} texts and the place of 4 marks')

if __name__=='__main__':main()
