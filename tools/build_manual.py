"""Build the PDF manual from the operating guide, data contract, and test record."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from weasyprint import CSS, HTML


def main():
    docs = Path(__file__).resolve().parents[1] / "docs"
    chapters = ["OPERATING_GUIDE.md", "DATA_CONTRACT.md", "VERIFICATION.md"]

    with TemporaryDirectory() as temporary_directory:
        html_file = Path(temporary_directory) / "manual.html"
        subprocess.run(
            [
                "pandoc", *chapters, "--from=gfm", "--to=html", "--standalone",
                "--metadata", "pagetitle=Midea UNILAND Flow Meter",
                "--output", str(html_file),
            ],
            cwd=docs,
            check=True,
        )
        HTML(filename=html_file, base_url=docs).write_pdf(
            docs / "GasFlowMonitor_Manual.pdf",
            stylesheets=[CSS(filename=docs / "manual.css")],
        )


if __name__ == "__main__":
    main()
