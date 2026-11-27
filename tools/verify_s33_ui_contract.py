#!/usr/bin/env python3
"""Static Qt UI diagnostics contract, not a substitute for native compilation."""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
CPP=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
HDR=(ROOT/'src/ui/MainWindow.h').read_text(encoding='utf-8')
REQUIRED={
    'S33UiTestReadinessAction':'File menu entrypoint',
    'S33UiTestReadinessDialog':'stable dialog accessibility ID',
    'S33UiTestReadinessSummary':'document metadata summary',
    'S33UiTestDrawingTable':'drawing revision evidence table',
    'S33ExportDiagnosticJsonButton':'atomic diagnostic exporter',
    'S33OpenDocumentAuditButton':'actual model audit action',
    'S33OpenRecoveryBrowserButton':'verified recovery browser action',
    'S33SelectDrawingOwnerButton':'drawing issue navigation',
    'document_.drawingSheetSourceStatus(part.id)':'real drawing source query',
    'cad::runDocumentAudit(document_)':'real project audit',
    'snapshot.insert("engineering_approval",false)':'not a certification',
    'snapshot.insert("native_test_verification","NOT_RECORDED_BY_THIS_DIALOG")':'not a native CTest claim',
    'QSaveFile file(filename)':'atomic output',
    'QFileDialog::getSaveFileName':'user-selected output',
}
def run():
    for token,description in REQUIRED.items():
        if token not in CPP:raise RuntimeError(f'Missing {description}: {token}')
    if 'void showUiTestingReadiness33();' not in HDR or 'void MainWindow::showUiTestingReadiness33()' not in CPP:
        raise RuntimeError('Qt UI testing dialog is not declared and defined')
    body=CPP.split('void MainWindow::showUiTestingReadiness33(){',1)[1].split('bool MainWindow::saveFile(bool as)',1)[0]
    forbidden=('document_.saveAs(', 'document_.refreshDrawingSheetSource(',
               'document_.reviewDrawingEdgeDimension(', 'document_.undo(',
               'document_.redo(', 'document_.setShapeFeatureTreesBatch(',
               'document_.setDrawingSheetSettings(')
    for token in forbidden:
        if token in body:raise RuntimeError('UI diagnostic must stay read-only: '+token)
    if not re.search(r'\bsource_body_count\b',body):raise RuntimeError('Missing drawing evidence export')
    print('PASS: Sprint33 Qt diagnostics source contract (native build not performed)')
if __name__=='__main__':run()
