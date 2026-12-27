# Ruínas do Silêncio — pacote de NPCs
1. Extraia o ZIP inteiro.
2. Abra Revisar_NPCs.html no navegador após extrair para avaliar sprites, movimento, retratos, falas e simular missões sem abrir o jogo.
3. Envie o pacote completo ao Codex. Fonte de integração: manifesto.json e integracao/LEIA_ME.md.
4. Os PNGs individuais e atlas são versões equivalentes; use somente o atlas na produção para evitar carregar sprites duplicados.
5. narrativa/dialogos_pt_BR.json é a fonte de verdade; narrativa/revisao_dialogos.twee é a vista editorial.
6. Testes locais: integracao/validar_assets.py, integracao/validar_narrativa.py e teste_animacao.cpp.
Não há novo mapa, executável ou alterações no repositório. A arte é original gerada a partir dos conceitos fornecidos e os sprites são recortados em PNG transparente. As animações têm seis poses ilustradas por personagem (repouso, fala, interação) e movimento procedural leve; não são longas sequências desenhadas à mão. A avaliação no jogo é indispensável. Não inclui dublagem.
