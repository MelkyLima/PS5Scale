"""Confere a geração gráfica do LPZ usando o ZIP de referência e Python 3."""
import argparse
import hashlib
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

SCRIPT_BLOB = "ad08045ba4cf208b496c0f3c65836ce7ddce70ff"
OUTPUTS = ("weights.bin", "pipe.h")


def verificar(arquivo):
    with zipfile.ZipFile(arquivo) as zip_lpz, tempfile.TemporaryDirectory() as temp:
        destino = Path(temp)
        (script,) = [n for n in zip_lpz.namelist() if n.endswith("/source/mihawk/mkpipe.py")]
        pasta = script.rsplit("/", 1)[0] + "/"
        dados = zip_lpz.read(script)
        blob = hashlib.sha1(b"blob " + str(len(dados)).encode() + b"\0" + dados)
        if blob.hexdigest() != SCRIPT_BLOB:
            raise ValueError("O gerador diverge da revisão auditada.")
        for item in zip_lpz.infolist():
            if not item.filename.startswith(pasta):
                continue
            nome = item.filename[len(pasta):]
            if not nome or Path(nome).name != nome or nome in OUTPUTS:
                continue
            if nome in ("mkpipe.py", "network.fgw") or nome.endswith((".bin", ".cache", ".txt")):
                (destino / nome).write_bytes(zip_lpz.read(item))
        subprocess.run([sys.executable, "-I", "-X", "utf8", "mkpipe.py"], cwd=temp, check=True)
        sucesso = True
        for nome in OUTPUTS:
            gerado = (destino / nome).read_bytes()
            original = zip_lpz.read(pasta + nome)
            igual = gerado == original
            print(f"{nome}: {'idêntico' if igual else 'divergente'} | SHA-256 {hashlib.sha256(gerado).hexdigest()}")
            if nome == "pipe.h" and not igual:
                def tokens(texto):
                    texto = re.sub(r"/\*.*?\*/|//[^\n]*", " ", texto.decode(), flags=re.S)
                    return re.findall(r"\w+|[^\s\w]", texto)
                print("Tokens do cabeçalho coincidem:", tokens(original) == tokens(gerado))
                for titulo, dados in (("ZIP", original), ("Gerado", gerado)):
                    linhas = dados.decode().splitlines()
                    print(titulo, [l for l in linhas if l.startswith("#define MP_") and any(k in l for k in ("COUNT", "NPASS", "NKERN", "NIMG", "WEIGHTS_BYTES"))][:12])
            sucesso = sucesso and igual
        return sucesso


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("zip", type=Path)
    sys.exit(0 if verificar(parser.parse_args().zip) else 1)

