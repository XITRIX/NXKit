import UIKit

final class FocusCell: UICollectionViewCell {
    private let artwork = UIImageView()
    private let caption = UILabel()
    private static let image = UIGraphicsImageRenderer(size: CGSize(width: 320, height: 140)).image { context in
        UIColor(red: 0.17, green: 0.28, blue: 0.43, alpha: 1).setFill()
        UIBezierPath(roundedRect: CGRect(x: 0, y: 0, width: 320, height: 140), cornerRadius: 16).fill()
    }

    override init(frame: CGRect) {
        super.init(frame: frame)
        isAccessibilityElement = true
        artwork.image = Self.image
        artwork.adjustsImageWhenAncestorFocused = true
        artwork.frame = contentView.bounds
        artwork.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        contentView.addSubview(artwork)
        caption.frame = artwork.bounds
        caption.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        caption.font = .systemFont(ofSize: 33, weight: .medium)
        caption.textColor = .white
        caption.textAlignment = .center
        artwork.overlayContentView.addSubview(caption)
    }

    required init?(coder: NSCoder) { fatalError("Programmatic cell") }

    func configure(_ title: String) {
        accessibilityIdentifier = title
        accessibilityLabel = title
        caption.text = title
    }
}

final class GridController: UIViewController, UICollectionViewDataSource, UICollectionViewDelegate {
    private let prefix: String
    private let grid: UICollectionView
    private let actions = UIButton(configuration: .bordered())
    private let result = UILabel()

    init(title: String) {
        prefix = title
        let layout = UICollectionViewFlowLayout()
        layout.itemSize = CGSize(width: 320, height: 140)
        layout.minimumInteritemSpacing = 140
        layout.minimumLineSpacing = 50
        grid = UICollectionView(frame: .zero, collectionViewLayout: layout)
        super.init(nibName: nil, bundle: nil)
        tabBarItem = UITabBarItem(title: title, image: nil, tag: 0)
    }

    required init?(coder: NSCoder) { fatalError("Programmatic screen") }

    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = UIColor(white: 0.08, alpha: 1)
        grid.backgroundColor = .clear
        grid.contentInsetAdjustmentBehavior = .never
        grid.remembersLastFocusedIndexPath = true
        grid.showsVerticalScrollIndicator = false
        grid.register(FocusCell.self, forCellWithReuseIdentifier: "card")
        grid.dataSource = self
        grid.delegate = self
        view.addSubview(grid)
        actions.setTitle("Actions", for: .normal)
        actions.accessibilityIdentifier = "Actions"
        actions.menu = UIMenu(children: [
            action("Open"),
            UIAction(title: "Unavailable", attributes: .disabled) { _ in },
            UIMenu(title: "Sort", children: [action("Newest", state: .on), action("Oldest")]),
            action("Remove", attributes: .destructive)
        ])
        actions.showsMenuAsPrimaryAction = true
        view.addSubview(actions)
        result.font = .systemFont(ofSize: 28)
        result.textColor = .white
        result.accessibilityIdentifier = "Result"
        view.addSubview(result)
    }

    override func viewDidLayoutSubviews() {
        super.viewDidLayoutSubviews()
        grid.frame = CGRect(x: view.bounds.midX - 620, y: 270, width: 1240, height: 520)
        actions.frame = CGRect(x: grid.frame.maxX - 190, y: 160, width: 190, height: 76)
        result.frame = CGRect(x: grid.frame.minX, y: 860, width: 620, height: 52)
    }

    override var preferredFocusEnvironments: [any UIFocusEnvironment] { [grid] }

    func collectionView(_ collectionView: UICollectionView, numberOfItemsInSection section: Int) -> Int { 12 }

    func collectionView(_ collectionView: UICollectionView, cellForItemAt indexPath: IndexPath) -> UICollectionViewCell {
        let cell = collectionView.dequeueReusableCell(withReuseIdentifier: "card", for: indexPath) as! FocusCell
        cell.configure("\(prefix) \(indexPath.item + 1)")
        return cell
    }

    private func action(_ title: String, attributes: UIMenuElement.Attributes = [], state: UIMenuElement.State = .off) -> UIAction {
        UIAction(title: title, attributes: attributes, state: state) { [weak self] _ in
            self?.result.text = title
        }
    }
}

@main
final class AppDelegate: UIResponder, UIApplicationDelegate {
    func application(_ application: UIApplication, configurationForConnecting session: UISceneSession,
                     options: UIScene.ConnectionOptions) -> UISceneConfiguration {
        let configuration = UISceneConfiguration(name: nil, sessionRole: session.role)
        configuration.delegateClass = SceneDelegate.self
        return configuration
    }
}

final class SceneDelegate: UIResponder, UIWindowSceneDelegate {
    var window: UIWindow?

    func scene(_ scene: UIScene, willConnectTo session: UISceneSession, options: UIScene.ConnectionOptions) {
        guard let scene = scene as? UIWindowScene else { return }
        let tabs = UITabBarController()
        tabs.overrideUserInterfaceStyle = .dark
        tabs.viewControllers = [GridController(title: "Browse"), GridController(title: "Library")]
        window = UIWindow(windowScene: scene)
        window?.rootViewController = tabs
        window?.makeKeyAndVisible()
    }
}
