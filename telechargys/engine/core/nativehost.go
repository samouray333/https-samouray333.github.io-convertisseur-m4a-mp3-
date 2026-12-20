package core

// Messagerie native : le moyen officiel de Chrome, Edge et Firefox pour qu'une extension parle à un programme
// installé (c'est ce qu'utilise IDM). Le navigateur lance un petit programme « hôte » et lui écrit sur l'entrée
// standard ; seules les extensions listées dans le manifeste de l'hôte y ont droit.

// NativeHostName : nom enregistré auprès des navigateurs.
const NativeHostName = "com.qmtech.telechargys"

// ExtensionIDs : extensions autorisées (identifiant fixé par la clé du manifeste de l'extension).
// Après publication sur le Chrome Web Store, ajouter ici l'identifiant attribué par la boutique.
var ExtensionIDs = []string{"imlpoofcdcljnnhgbbofmnbcedgcpmia"}

// FirefoxExtensionID : identifiant de l'extension Firefox (browser_specific_settings du manifeste).
const FirefoxExtensionID = "telechargys@qmtech.app"

// ChromeHostManifest / FirefoxHostManifest : fichiers JSON à enregistrer auprès des navigateurs.
func ChromeHostManifest(hostPath string) map[string]any {
	var origins []string
	for _, id := range ExtensionIDs {
		origins = append(origins, "chrome-extension://"+id+"/")
	}
	return map[string]any{"name": NativeHostName, "description": "Telechargys", "path": hostPath, "type": "stdio", "allowed_origins": origins}
}

func FirefoxHostManifest(hostPath string) map[string]any {
	return map[string]any{"name": NativeHostName, "description": "Telechargys", "path": hostPath, "type": "stdio", "allowed_extensions": []string{FirefoxExtensionID}}
}
