"""Calcul de résistance (éléments finis en cubes, matière pleine) : épaule bloquée sur le disque, 10 N au bout du bras.
10 N, c'est plus que ce que les aimants tiennent : en vrai, le bras se décroche avant. Limite prise pour le PLA : 25 MPa."""
from commun import *
from scipy.ndimage import label
from scipy.sparse import coo_matrix
from scipy.sparse.linalg import cg, LinearOperator
import igl
def ke(E, nu):
    C = E / ((1 + nu) * (1 - 2 * nu)) * np.block([[np.full((3, 3), nu) + np.eye(3) * (1 - 2 * nu), np.zeros((3, 3))], [np.zeros((3, 3)), np.eye(3) * (1 - 2 * nu) / 2]])
    X = np.array([[i, j, k] for i in (0, 1) for j in (0, 1) for k in (0, 1)]) * 2 - 1; g = 1 / 3 ** .5
    def Bm(p):
        N = np.array([[X[a, d] * np.prod([1 + X[a, e] * p[e] for e in range(3) if e != d]) / 8 for a in range(8)] for d in range(3)]) * 2
        B = np.zeros((6, 24))
        for a in range(8):
            x, y, z = N[:, a]; B[:, 3 * a:3 * a + 3] = [[x, 0, 0], [0, y, 0], [0, 0, z], [y, x, 0], [0, z, y], [z, 0, x]]
        return B
    K = sum(Bm((a, b, c)).T @ C @ Bm((a, b, c)) for a in (-g, g) for b in (-g, g) for c in (-g, g)) / 8
    return K, C @ Bm((0, 0, 0))
def calc(path, h, fixe, bout, F):
    m = trimesh.load(path); lo, hi = m.bounds; ax = [np.arange(l + h / 2, u, h) for l, u in zip(lo, hi)]
    P = np.stack(np.meshgrid(*ax, indexing='ij'), -1); sh = P.shape[:3]
    m.merge_vertices(); W = igl.fast_winding_number(np.asarray(m.vertices, float), np.asarray(m.faces, np.int64), P.reshape(-1, 3)) > .5
    lab, _ = label(W.reshape(sh)); S = lab == np.bincount(lab.ravel())[1:].argmax() + 1
    e = np.argwhere(S); nn = np.array(sh) + 1; cn = np.array([[i, j, k] for i in (0, 1) for j in (0, 1) for k in (0, 1)])
    ids = np.stack([np.ravel_multi_index((e + c).T, nn) for c in cn], 1); u, inv = np.unique(ids, return_inverse=True); inv = inv.reshape(ids.shape)
    X = np.stack(np.unravel_index(u, nn), 1) * h + lo; dof = (inv[:, :, None] * 3 + np.arange(3)).reshape(len(e), 24)
    K0, SB = ke(3000., .35); K0 = K0 * h
    A = coo_matrix((np.tile(K0.ravel(), len(e)), (np.repeat(dof, 24, 1).ravel(), np.tile(dof, (1, 24)).ravel()))).tocsr()
    fx = fixe(X); T = bout(X); assert fx.sum() > 5 and T.sum() > 2; lib = np.repeat(~fx, 3); A = A[lib][:, lib]; D = 1 / A.diagonal(); C = P.reshape(-1, 3)[S.ravel()]
    ok = ~(fixe(C) | bout(C)); r = []
    for d in range(3):
        f = np.zeros((len(u), 3)); f[T, d] = F / T.sum(); x, inf = cg(A, f.ravel()[lib], rtol=1e-4, maxiter=4000, M=LinearOperator(A.shape, lambda v: D * v)); assert inf == 0
        U = np.zeros(len(u) * 3); U[lib] = x; s = (U[dof] @ SB.T) / h
        vm = np.sqrt(.5 * ((s[:, 0] - s[:, 1]) ** 2 + (s[:, 1] - s[:, 2]) ** 2 + (s[:, 2] - s[:, 0]) ** 2) + 3 * (s[:, 3:] ** 2).sum(1)) * ok
        r.append((vm.max(), np.abs(U).max()))
    s, d = max(a for a, _ in r), max(b for _, b in r); return s, d, len(e)
if __name__ == '__main__':
    n = sys.argv[2]; p = f'{sys.argv[1]}/bras_{n}.stl'
    m = trimesh.load(p); r = np.hypot(m.vertices[:, 1], m.vertices[:, 2]); t = m.vertices[r.argmax()]
    s, d, ne = calc(p, float(sys.argv[3]), lambda X: (X[:, 0] < 1.0) & (np.hypot(X[:, 1], X[:, 2]) < 19), lambda X: np.linalg.norm(X - t, axis=1) < 6, 10.)
    print(f'{n:12s} {ne} cubes  contrainte max {s:.1f} MPa  coefficient {25/s:.1f}  fleche {d:.2f} mm')
