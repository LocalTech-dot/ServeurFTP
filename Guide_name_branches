# ServeurFTP
Création d'un serveur FTP et de son client en C.

## Workflow Git

### Branches
- `main` : version stable, uniquement mise à jour depuis `dev` à la fin d'une étape.
- `dev` : branche d'intégration, toutes les fonctionnalités y sont fusionnées.
- Une branche courte par tâche, créée depuis `dev`, supprimée après fusion.

### Nommage : `type/numéro-description-courte`
| Type | Usage | Exemple |
|---|---|---|
| `feature/` | nouvelle fonctionnalité | `feature/12-recv-line` |
| `fix/` | correction de bug | `fix/20-zombie-processes` |
| `docs/` | documentation | `docs/25-readme-protocole` |
| `test/` | tests | `test/30-script-transfert` |

Règles : minuscules, tirets à la place des espaces, le numéro est celui de l'issue.

### Déroulé d'une tâche
```bash
git checkout dev
git pull origin dev
git checkout -b feature/12-recv-line
# ... on code, on commite ...
git push -u origin feature/12-recv-line
```
Puis ouvrir une Pull Request vers `dev`, avec `Closes #12` dans la description. Un autre membre relit et approuve avant la fusion.
